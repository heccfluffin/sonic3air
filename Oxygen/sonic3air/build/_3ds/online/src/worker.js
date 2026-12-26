/*
*	Sonic 3 A.I.R. for the Nintendo 3DS (unofficial port): the server for the Sonic Gear's online mode.
*
*	It's a letter box. Each 3DS leaves a small note (what the player is doing, emotes, gifts) and picks up those of its friends.
*	Notes are only handed over if both have entered the other's friend code. They are kept in memory for up to a minute and never
*	stored or logged; there are no accounts.
*
*	A friend code is calculated from a random key that only the player's own 3DS knows, so nobody can use someone else's code.
*
*	POST /v1/notes, all numbers little endian:
*		"S3AG", version (1), 16 bytes key, number of friends (up to 16), 7 bytes code for each, length of the note, note
*	Answer:
*		"S3AG", version (1), seconds until the next visit, number of notes, and for each: 7 bytes code, length, note
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

import { DurableObject } from "cloudflare:workers";
import { LetterBox, MAX_REQUEST_SIZE } from "./letterbox.js";

export default {
	async fetch(request, env) {
		const url = new URL(request.url);
		if (url.pathname === "/v1/notes" && request.method === "POST") {
			// Whatever can't be right doesn't even get to the letter box
			const length = Number(request.headers.get("content-length") || 0);
			if (!(length > 0 && length <= MAX_REQUEST_SIZE))
				return new Response(null, { status: 400 });
			return env.LETTERBOX.getByName("all").fetch(request);
		}
		if (url.pathname === "/" && request.method === "GET")
			return new Response("This is the letter box for the Sonic Gear's online mode (Sonic 3 A.I.R. for the 3DS). It's working!\n", { headers: { "content-type": "text/plain; charset=utf-8" } });
		return new Response(null, { status: 404 });
	}
};

export class Hub extends DurableObject {
	constructor(ctx, env) {
		super(ctx, env);
		this.letterBox = new LetterBox();
	}

	async fetch(request) {
		const body = new Uint8Array(await request.arrayBuffer());
		const answer = await this.letterBox.visit(body, Date.now());
		if (answer === null)
			return new Response(null, { status: 400 });
		return new Response(answer, { headers: { "content-type": "application/octet-stream", "cache-control": "no-store" } });
	}
}
