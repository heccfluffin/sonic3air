// Bug reports, without anything from Cloudflare, so it can be tested and run anywhere. See worker.js for the requests.
// "sql" is a Durable Object's "ctx.storage.sql", or anything with the same "exec"

export const MAX_REPORT_SIZE = 4 * 1024 * 1024;

const MAGIC = [0x53, 0x33, 0x41, 0x52, 1];		// "S3AR", version 1
const PART_SIZE = 1024 * 1024;					// A row can't have more than 2 MB
const KEEP_TIME = 30 * 24 * 60 * 60 * 1000;
const MAX_KEPT = 100;							// That's 400 MB at most
const DAY = 24 * 60 * 60 * 1000;
const MAX_PER_DAY = 60;
const HOUR = 60 * 60 * 1000;
const MAX_PER_VISITOR = 6;						// Per hour

export class ReportDesk {
	constructor(sql) {
		this.sql = sql;
		this.visitors = new Map();				// Only in memory: who -> when
		sql.exec("CREATE TABLE IF NOT EXISTS reports (id INTEGER PRIMARY KEY AUTOINCREMENT, time INTEGER NOT NULL, size INTEGER NOT NULL)");
		sql.exec("CREATE TABLE IF NOT EXISTS parts (report INTEGER NOT NULL, part INTEGER NOT NULL, data BLOB NOT NULL, PRIMARY KEY (report, part))");
	}

	// Returns { status, number }
	add(body, visitor, now) {
		if (body.length < MAGIC.length + 8 || MAGIC.some((value, k) => body[k] !== value))
			return { status: 400 };
		if (body.length > MAX_REPORT_SIZE)
			return { status: 413 };
		this.forget(now);

		const times = this.visitors.get(visitor) ?? [];
		const [{ kept }] = [...this.sql.exec("SELECT COUNT(*) AS kept FROM reports")];
		const [{ today }] = [...this.sql.exec("SELECT COUNT(*) AS today FROM reports WHERE time > ?", now - DAY)];
		if (times.length >= MAX_PER_VISITOR || kept >= MAX_KEPT || today >= MAX_PER_DAY)
			return { status: 429 };
		this.visitors.set(visitor, [...times, now]);

		const [{ id }] = [...this.sql.exec("INSERT INTO reports (time, size) VALUES (?, ?) RETURNING id", now, body.length)];
		for (let part = 0; part * PART_SIZE < body.length; ++part)
			this.sql.exec("INSERT INTO parts (report, part, data) VALUES (?, ?, ?)", id, part, body.slice(part * PART_SIZE, (part + 1) * PART_SIZE));
		return { status: 200, number: id };
	}

	list(now) {
		this.forget(now);
		return [...this.sql.exec("SELECT id, time, size FROM reports ORDER BY id")].map(({ id, time, size }) => ({ number: id, time: new Date(time).toISOString(), size }));
	}

	get(number) {
		const parts = [...this.sql.exec("SELECT data FROM parts WHERE report = ? ORDER BY part", number)].map(({ data }) => new Uint8Array(data));
		if (parts.length === 0)
			return null;
		const whole = new Uint8Array(parts.reduce((sum, part) => sum + part.length, 0));
		let position = 0;
		for (const part of parts) {
			whole.set(part, position);
			position += part.length;
		}
		return whole;
	}

	remove(number) {
		const isThere = [...this.sql.exec("SELECT id FROM reports WHERE id = ?", number)].length > 0;
		this.sql.exec("DELETE FROM parts WHERE report = ?", number);
		this.sql.exec("DELETE FROM reports WHERE id = ?", number);
		return isThere;
	}

	forget(now) {
		this.sql.exec("DELETE FROM parts WHERE report IN (SELECT id FROM reports WHERE time < ?)", now - KEEP_TIME);
		this.sql.exec("DELETE FROM reports WHERE time < ?", now - KEEP_TIME);
		for (const [visitor, times] of this.visitors) {
			const recent = times.filter((time) => time > now - HOUR);
			if (recent.length > 0)
				this.visitors.set(visitor, recent);
			else
				this.visitors.delete(visitor);
		}
	}
}

// "Authorization: Bearer ...", compared without telling by the time it takes how much of it was right
export async function isKeyRight(header, key) {
	if (!key || !header || !header.startsWith("Bearer "))
		return false;
	const hash = async (text) => new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text)));
	const [given, wanted] = await Promise.all([hash(header.slice(7).trim()), hash(key.trim())]);
	return wanted.reduce((difference, value, k) => difference | (value ^ given[k]), 0) === 0;
}
