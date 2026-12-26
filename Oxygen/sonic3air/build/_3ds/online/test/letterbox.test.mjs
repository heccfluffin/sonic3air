import test from "node:test";
import assert from "node:assert/strict";
import { LetterBox, getCode, CODE_SIZE, MAX_FRIENDS } from "../src/letterbox.js";

const NOW = 1800000000000;
const makeKey = (value) => new Uint8Array(16).fill(value);
const makeNote = (text) => new TextEncoder().encode(text);

function makeRequest(key, friends, note) {
	return new Uint8Array([0x53, 0x33, 0x41, 0x47, 1, ...key, friends.length, ...friends.flatMap((code) => [...code]), note.length, ...note]);
}

function readAnswer(answer) {
	assert.deepEqual([...answer.slice(0, 5)], [0x53, 0x33, 0x41, 0x47, 1]);
	const notes = [];
	let position = 7;
	for (let k = 0; k < answer[6]; ++k) {
		const size = answer[position + CODE_SIZE];
		notes.push({ code: [...answer.slice(position, position + CODE_SIZE)], text: new TextDecoder().decode(answer.slice(position + CODE_SIZE + 1, position + CODE_SIZE + 1 + size)) });
		position += CODE_SIZE + 1 + size;
	}
	assert.equal(position, answer.length);
	return { pause: answer[5], notes };
}

const keys = [makeKey(1), makeKey(2), makeKey(3)];
const codes = await Promise.all(keys.map(getCode));
const visit = async (box, who, friends, text, now = NOW) => readAnswer(await box.visit(makeRequest(keys[who], friends.map((k) => codes[k]), makeNote(text)), now));

test("friends get each other's notes", async () => {
	const box = new LetterBox();
	assert.equal((await visit(box, 0, [1], "Sonic")).notes.length, 0);
	const answer = await visit(box, 1, [0], "Tails");
	assert.deepEqual(answer.notes, [{ code: [...codes[0]], text: "Sonic" }]);
	assert.ok(answer.pause < (await visit(box, 2, [], "Knuckles")).pause);
	assert.equal((await visit(box, 0, [1], "Sonic")).notes[0].text, "Tails");
});

test("one side alone isn't enough", async () => {
	const box = new LetterBox();
	await visit(box, 0, [], "Sonic");
	assert.equal((await visit(box, 1, [0], "Tails")).notes.length, 0);
	await visit(box, 0, [2], "Sonic");
	assert.equal((await visit(box, 1, [0], "Tails")).notes.length, 0);
	await visit(box, 0, [2, 1], "Sonic");
	assert.equal((await visit(box, 1, [0], "Tails")).notes.length, 1);
	await visit(box, 0, [2], "Sonic");			// Removed again
	assert.equal((await visit(box, 1, [0], "Tails")).notes.length, 0);
});

test("notes are gone after a minute", async () => {
	const box = new LetterBox();
	await visit(box, 0, [1], "Sonic");
	assert.equal((await visit(box, 1, [0], "Tails", NOW + 59000)).notes.length, 1);
	assert.equal((await visit(box, 1, [0], "Tails", NOW + 60000)).notes.length, 0);
	assert.equal(box.players.size, 1);
	await visit(box, 0, [1], "Sonic", NOW + 70000);
	await visit(box, 1, [0], "Tails", NOW + 80000);
	await visit(box, 0, [1], "Sonic", NOW + 100000);
	assert.equal((await visit(box, 2, [], "Knuckles", NOW + 141000)).notes.length, 0);
	assert.deepEqual([...box.players.values()].map((player) => new TextDecoder().decode(player.note)), ["Sonic", "Knuckles"]);
});

test("nobody gets their own note, or one twice", async () => {
	const box = new LetterBox();
	await visit(box, 0, [0, 1], "Sonic");
	assert.equal((await visit(box, 0, [0], "Sonic")).notes.length, 0);
	await visit(box, 0, [1], "Sonic");
	assert.equal((await visit(box, 1, [0, 0, 0], "Tails")).notes.length, 1);
});

test("junk is refused", async () => {
	const box = new LetterBox();
	const good = makeRequest(keys[0], [codes[1]], makeNote("Sonic"));
	assert.notEqual(await box.visit(good, NOW), null);
	for (let size = 0; size < good.length; ++size)
		assert.equal(await box.visit(good.slice(0, size), NOW), null);
	assert.equal(await box.visit(new Uint8Array([...good, 0]), NOW), null);
	for (const position of [0, 1, 2, 3, 4, 21]) {
		const bad = good.slice();
		bad[position] ^= 0x55;
		assert.equal(await box.visit(bad, NOW), null);
	}
	assert.equal(await box.visit(makeRequest(keys[0], Array(MAX_FRIENDS + 1).fill(codes[1]), makeNote("x")), NOW), null);
	assert.equal(await box.visit(makeRequest(keys[0], [], new Uint8Array(201)), NOW), null);
	assert.equal(await box.visit(makeRequest(keys[0], [], new Uint8Array(0)), NOW), null);
	assert.notEqual(await box.visit(makeRequest(keys[0], Array(MAX_FRIENDS).fill(codes[1]), new Uint8Array(200)), NOW), null);
});

test("busy days", async () => {
	const box = new LetterBox();
	const quiet = (await visit(box, 0, [], "Sonic")).pause;
	box.visits = 90000;
	const busy = (await visit(box, 0, [], "Sonic")).pause;
	assert.ok(busy > quiet && busy <= 25);
	assert.equal((await visit(box, 0, [], "Sonic", NOW + 86400000)).pause, quiet);
});

test("the code is the one the game calculates", async () => {
	// The same key and code are in the game's own tests (hosttest/main.cpp, "online")
	assert.equal(Buffer.from(await getCode(Uint8Array.from({ length: 16 }, (_, k) => k * 7 + 1))).toString("hex"), "f59e489a871616");
});
