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
*	It also takes bug reports, which players send on purpose (SONIC GEAR > PHOTOS > REPORT A BUG). Those do get stored, for 30 days at most,
*	until whoever fixes the bugs has picked them up. That only works once the Worker has a secret named REPORTS_KEY; without it, no report
*	is accepted.
*
*	POST /v1/reports			a report (see tools/read_report.py), the answer is its number
*	GET /v1/reports				the list; this one and the next two only with "Authorization: Bearer <REPORTS_KEY>"
*	GET /v1/reports/<number>	one of them
*	DELETE /v1/reports/<number>
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

import { DurableObject } from "cloudflare:workers";
import { LetterBox, MAX_REQUEST_SIZE } from "./letterbox.js";
import { ReportDesk, MAX_REPORT_SIZE, isKeyRight } from "./reports.js";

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
		if (url.pathname === "/v1/reports" && request.method === "POST") {
			if (!env.REPORTS_KEY)
				return new Response(null, { status: 503 });
			const length = Number(request.headers.get("content-length") || 0);
			if (!(length > 0 && length <= MAX_REPORT_SIZE))
				return new Response(null, { status: (length > 0) ? 413 : 400 });
			return env.REPORTS.getByName("all").fetch(request);
		}
		if (/^\/v1\/reports(\/\d{1,9})?$/.test(url.pathname) && (request.method === "GET" || (request.method === "DELETE" && url.pathname !== "/v1/reports"))) {
			if (!await isKeyRight(request.headers.get("authorization"), env.REPORTS_KEY))
				return new Response(null, { status: 401 });
			return env.REPORTS.getByName("all").fetch(request);
		}
		if (url.pathname === "/" && request.method === "GET")
			return new Response("This is the letter box for the Sonic Gear's online mode (Sonic 3 A.I.R. for the 3DS). It's working!\n"
				+ (env.REPORTS_KEY ? "Bug reports: open.\n" : "Bug reports: not set up (there's no secret named REPORTS_KEY).\n"), { headers: { "content-type": "text/plain; charset=utf-8" } });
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

export class Reports extends DurableObject {
	constructor(ctx, env) {
		super(ctx, env);
		this.desk = new ReportDesk(ctx.storage.sql);
	}

	async fetch(request) {
		const now = Date.now();
		const headers = { "cache-control": "no-store" };
		if (request.method === "POST") {
			const body = new Uint8Array(await request.arrayBuffer());
			const result = this.ctx.storage.transactionSync(() => this.desk.add(body, request.headers.get("cf-connecting-ip") ?? "", now));
			return new Response((result.status === 200) ? String(result.number) : null, { status: result.status, headers });
		}
		const number = Number(new URL(request.url).pathname.split("/")[3] ?? 0);
		if (request.method === "DELETE")
			return new Response(null, { status: this.desk.remove(number) ? 204 : 404, headers });
		if (number === 0)
			return Response.json(this.desk.list(now), { headers });
		const report = this.desk.get(number);
		return new Response(report, { status: (report === null) ? 404 : 200, headers: { ...headers, "content-type": "application/octet-stream" } });
	}
}
