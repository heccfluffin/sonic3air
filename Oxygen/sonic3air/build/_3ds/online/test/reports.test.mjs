import test from "node:test";
import assert from "node:assert/strict";
import { DatabaseSync } from "node:sqlite";
import { ReportDesk, MAX_REPORT_SIZE, isKeyRight } from "../src/reports.js";

const NOW = 1800000000000;
const HOUR = 60 * 60 * 1000;

// The same as Cloudflare's "sql.exec", as far as it's used
function makeDesk() {
	const database = new DatabaseSync(":memory:");
	return new ReportDesk({ exec: (query, ...values) => database.prepare(query).all(...values) });
}

function makeReport(size) {
	const report = new Uint8Array(size).map((_, k) => (k * 7 + (k >> 8)) & 0xff);
	report.set([0x53, 0x33, 0x41, 0x52, 1]);
	return report;
}

test("a report comes back just as it was sent, also in several parts", () => {
	const desk = makeDesk();
	for (const size of [100, 1024 * 1024, 2500000, MAX_REPORT_SIZE]) {
		const report = makeReport(size);
		const { status, number } = desk.add(report, "a" + size, NOW);
		assert.equal(status, 200);
		assert.deepEqual(desk.get(number), report);
	}
	assert.deepEqual(desk.list(NOW).map(({ number, size }) => [number, size]), [[1, 100], [2, 1024 * 1024], [3, 2500000], [4, MAX_REPORT_SIZE]]);
});

test("what isn't a report isn't taken", () => {
	const desk = makeDesk();
	assert.equal(desk.add(new Uint8Array(100), "a", NOW).status, 400);
	assert.equal(desk.add(makeReport(8), "a", NOW).status, 400);
	assert.equal(desk.add(makeReport(MAX_REPORT_SIZE + 1), "a", NOW).status, 413);
	assert.deepEqual(desk.list(NOW), []);
});

test("nobody can flood it", () => {
	const desk = makeDesk();
	const report = makeReport(50);
	for (let k = 0; k < 6; ++k)
		assert.equal(desk.add(report, "a", NOW + k).status, 200);
	assert.equal(desk.add(report, "a", NOW + 10).status, 429);
	assert.equal(desk.add(report, "b", NOW + 10).status, 200);
	assert.equal(desk.add(report, "a", NOW + HOUR + 10).status, 200);
	let taken = 8;
	for (let k = 0; k < 200; ++k)
		taken += (desk.add(report, "c" + k, NOW + HOUR + 20).status === 200) ? 1 : 0;
	assert.equal(taken, 60);
	for (let k = 0; k < 200; ++k)
		taken += (desk.add(report, "d" + k, NOW + 26 * HOUR).status === 200) ? 1 : 0;
	assert.equal(taken, 100);
});

test("they're gone when they've been picked up, and after 30 days", () => {
	const desk = makeDesk();
	desk.add(makeReport(50), "a", NOW);
	desk.add(makeReport(60), "a", NOW);
	assert.equal(desk.remove(1), true);
	assert.equal(desk.remove(1), false);
	assert.equal(desk.get(1), null);
	assert.equal(desk.get(2).length, 60);
	assert.equal(desk.list(NOW + 29 * 24 * HOUR).length, 1);
	assert.equal(desk.list(NOW + 31 * 24 * HOUR).length, 0);
	assert.equal(desk.get(2), null);
	assert.equal(desk.add(makeReport(50), "a", NOW + 31 * 24 * HOUR).number, 3);		// Numbers don't get used again
});

test("reading needs the key", async () => {
	assert.equal(await isKeyRight("Bearer secret", "secret"), true);
	assert.equal(await isKeyRight("Bearer secret", "secret\n"), true);
	for (const [header, key] of [["Bearer secre", "secret"], ["secret", "secret"], ["Bearer ", ""], ["Bearer undefined", undefined], [null, "secret"]])
		assert.equal(await isKeyRight(header, key), false);
});
