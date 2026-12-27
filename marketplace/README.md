# The marketplace for forms

A small server where people share forms. The one of MeGUI is [here](https://br-bitter-poetry-bn6mi2c8-market.compute.c-10.us-east-2.aws.neon.tech/), and this is how to run your own. The designer shows them under **Market**. It keeps forms, names people typed, likes and reports. There are no accounts and no passwords: whoever shares a form gets a key for it, and the designer keeps that key so the person can take the form back.

## On a computer of yours

You need Node 22.13 or newer, nothing else.

```sh
node server.mjs          # http://127.0.0.1:8787, everything is in the file market.db
```

| Variable | What it does |
|---|---|
| `PORT`, `HOST` | Where it listens. `HOST=0.0.0.0` lets other computers in |
| `MARKET_DB` | The file with the forms |
| `MARKET_ADMIN` | A long secret, 16 characters or more. With it you can hide and delete every form |
| `MARKET_PROXY=1` | Only when it is behind a proxy of yours that sets `X-Forwarded-For` |

It speaks HTTP. For the internet, put a proxy with HTTPS before it, such as Caddy.

## On Neon, for free

This is how the one of MeGUI runs: the database and the server are in one [Neon](https://neon.com) project. Make a project in a region that has Functions, such as AWS US East (Ohio), install [its command line](https://neon.com/docs/cli/install), and then in this folder:

```sh
neon link --no-env-pull
neon functions deploy market --src neon.mjs --env MARKET_ADMIN=a-long-secret-of-yours
```

It prints the address. The tables are made at the first visit, and Neon gives the server its database itself.

## Tell the designer

Type the address into **Market > Address**, or put it into `src/pro.h` as `MG_MARKET` before you build, so everybody who gets your designer has it.

## What it does for safety

- A form is text of at most 64 KB. Shader code people wrote themselves and links to web pages are refused, and the designer checks this again before it shows a form.
- 10 forms a day from one address. The address itself is not kept, only a hash of it.
- A form that 3 people report is hidden until you look at it.

`node test.mjs` runs its tests.
