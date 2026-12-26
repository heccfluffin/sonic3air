// The letter box itself, without anything from Cloudflare, so it can be tested and run anywhere. See worker.js for the format

export const KEY_SIZE = 16;
export const CODE_SIZE = 7;
export const MAX_FRIENDS = 16;
export const MAX_NOTE_SIZE = 200;
export const MAX_REQUEST_SIZE = 4 + 1 + KEY_SIZE + 1 + MAX_FRIENDS * CODE_SIZE + 1 + MAX_NOTE_SIZE;

const MAGIC = [0x53, 0x33, 0x41, 0x47];			// "S3AG"
const VERSION = 1;
const KEEP_TIME = 60 * 1000;					// Long enough to miss a visit or two
const MAX_PLAYERS = 10000;						// At once. That's a few MB
const TIME_WITH_FRIENDS = 5;					// Seconds until the next visit
const TIME_ALONE = 15;
const FREE_VISITS = 100000;						// Per day, with Cloudflare's free plan

const toHex = (bytes) => Array.from(bytes, (b) => b.toString(16).padStart(2, "0")).join("");

// 55 bits: the game shows them as 11 letters and digits, and one more to find typos
export async function getCode(key) {
	const text = new TextEncoder().encode("Sonic Gear friend code");
	const data = new Uint8Array(text.length + key.length);
	data.set(text);
	data.set(key, text.length);
	const code = new Uint8Array(await crypto.subtle.digest("SHA-256", data)).slice(0, CODE_SIZE);
	code[CODE_SIZE - 1] &= 0x7f;
	return code;
}

export class LetterBox {
	constructor() {
		this.players = new Map();		// Code -> { note, friends, time }, whoever was here last at the end
		this.day = 0;
		this.visits = 0;
	}

	async visit(body, now) {
		const request = this.read(body);
		if (request === null)
			return null;
		const myCode = await getCode(request.key);
		const me = toHex(myCode);
		this.count(now);
		this.forget(now);

		// Being removed and put back moves it to the end
		this.players.delete(me);
		if (this.players.size < MAX_PLAYERS)
			this.players.set(me, { note: request.note, friends: new Set(request.friends.map(toHex)), time: now });

		const found = [];
		for (const code of request.friends) {
			const hex = toHex(code);
			const other = this.players.get(hex);
			if (hex !== me && other !== undefined && other.friends.has(me) && !found.some((entry) => entry.hex === hex))
				found.push({ hex, code, note: other.note });
		}

		const answer = new Uint8Array(7 + found.reduce((sum, entry) => sum + CODE_SIZE + 1 + entry.note.length, 0));
		answer.set(MAGIC);
		answer[4] = VERSION;
		answer[5] = this.getPause(found.length > 0);
		answer[6] = found.length;
		let position = 7;
		for (const { code, note } of found) {
			answer.set(code, position);
			answer[position + CODE_SIZE] = note.length;
			answer.set(note, position + CODE_SIZE + 1);
			position += CODE_SIZE + 1 + note.length;
		}
		return answer;
	}

	read(body) {
		const start = 4 + 1 + KEY_SIZE + 1;
		if (body.length < start + 1 || body.length > MAX_REQUEST_SIZE || MAGIC.some((value, k) => body[k] !== value) || body[4] !== VERSION)
			return null;
		const numFriends = body[start - 1];
		const noteStart = start + numFriends * CODE_SIZE + 1;
		if (numFriends > MAX_FRIENDS || body.length < noteStart)
			return null;
		const noteSize = body[noteStart - 1];
		if (noteSize === 0 || noteSize > MAX_NOTE_SIZE || body.length !== noteStart + noteSize)
			return null;
		const friends = [];
		for (let k = 0; k < numFriends; ++k)
			friends.push(body.slice(start + k * CODE_SIZE, start + (k + 1) * CODE_SIZE));
		return { key: body.slice(5, 5 + KEY_SIZE), friends, note: body.slice(noteStart) };
	}

	forget(now) {
		for (const [code, player] of this.players) {
			if (now - player.time < KEEP_TIME)
				break;			// All others are newer
			this.players.delete(code);
		}
	}

	count(now) {
		const day = Math.floor(now / 86400000);
		if (day !== this.day) {
			this.day = day;
			this.visits = 0;
		}
		++this.visits;
	}

	// On a busy day everyone comes less often, so the free visits last until midnight
	getPause(withFriends) {
		const used = this.visits / FREE_VISITS;
		const factor = (used < 0.6) ? 1 : (used < 0.85) ? 2 : 3;
		return Math.min((withFriends ? TIME_WITH_FRIENDS : TIME_ALONE) * factor, 25);
	}
}
