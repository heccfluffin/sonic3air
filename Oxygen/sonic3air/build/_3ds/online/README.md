# The letter box for the Sonic Gear's online mode

A tiny server for **ONLINE** in the Sonic Gear of Sonic 3 A.I.R. on the Nintendo 3DS (unofficial port). Each 3DS leaves a small note
here (what you're playing, an emote, a gift, a prank) and picks up those of its friends.

## What it knows about you

- Your notes are never stored and never logged by this program. One stays in memory for up to a minute, then it's gone.
- There are no accounts, no names and no e-mail addresses. A friend code is calculated from a random key that only your own 3DS has.
- Notes are only handed over if **both** have entered the other's friend code.
- The notes aren't secret from whoever runs the server. Cloudflare, where it runs, handles the connections, so it sees IP addresses like any web host.

## Bug reports

**REPORT A BUG** (Sonic Gear > PHOTOS) sends a report here, and only when the player presses SEND. Those **are stored**, until they've been
picked up, or for 30 days at most. What's in one:

- what the player typed, and the photo they picked (both screens, so also a friend's name if it's on there)
- if they leave it switched on: a clip of the 10 seconds before the photo, and the end of the game's log, with the names of friends and the
  network addresses taken out
- the build, the level, the character and the list of mods. No name, no friend code, no account.

To stop floods, the server keeps in memory for an hour which address has sent how many; that never gets stored.

They're only accepted if the Worker has a secret named `REPORTS_KEY`, and can only be read with that key:

1. In the Cloudflare dashboard, open the Worker > **Settings** > **Variables and Secrets** > **Add**.
2. Type: **Secret**, name: `REPORTS_KEY`, value: a long password (a password manager can make one up). Then **Deploy**.
3. Open the Worker's web address. It should say *"Bug reports: open."*

`python3 tools/read_report.py <address>` fetches the reports with the key from the environment variable `REPORTS_KEY`, and makes a text file, a
picture and a video out of each.

## Run your own, for free

You need a free [Cloudflare](https://dash.cloudflare.com/sign-up) account and a GitHub account. No credit card for the free plan.

1. Press this button and sign in:

   [![Deploy to Cloudflare](https://deploy.workers.cloudflare.com/button)](https://deploy.workers.cloudflare.com/?url=https://github.com/heccfluffin/sonic3air/tree/3ds-gpu-drawer/Oxygen/sonic3air/build/_3ds/online)

   It makes a copy of this folder in your GitHub account and starts it in your Cloudflare account.
2. When it's done, you get a web address like `https://sonic3air3ds.<your name>.workers.dev`. Open it: it should say *"It's working!"*
3. Put that address into the file `sdmc:/3ds/sonic3air/savedata/3ds_online_server.txt` (just the address, nothing else), on your 3DS and on those of your friends.

Or connect your own fork of the repository to a Worker. In the Worker's **Settings** > **Build**, choose the branch that has this folder, and
set the **Root directory** to `Oxygen/sonic3air/build/_3ds/online`. Leave Cloudflare Access off: a 3DS can't get past its login page.

Or with [Node.js](https://nodejs.org/) on a PC, in this folder:

```bash
npm install
```

```bash
npx wrangler deploy
```

## Good to know

- The free plan has a daily limit. If it's used up, ONLINE takes a break until midnight UTC. Nothing breaks, and nothing costs money.
- To stop it, delete the Worker in the Cloudflare dashboard.
- `npm test` runs the tests, `npx wrangler dev` starts it on your own PC.
