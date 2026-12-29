# The marketplace and the accounts

A small server where people share forms and keep their own. The one of MeGUI is [here](https://br-bitter-poetry-bn6mi2c8-market.compute.c-10.us-east-2.aws.neon.tech/), and this is how to run your own. MeGUI Hub shows them under **Market**, and the account with the round button at the top right.

Anybody can share without an account: they get a key for the form, and the Hub keeps it so they can take the form back. With an account, a form belongs to the account.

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

## Accounts, Pro and the owner

Everything about accounts is in the same database:

| Table | What is in it |
|---|---|
| `accounts` | Names, passwords as scrypt hashes, and until when somebody has Pro. No email addresses |
| `sessions`, `codes` | Hashes of the texts that keep people signed in, and of codes for Pro. The texts themselves are not kept |
| `mine`, `forms`, `shared` | Forms people keep for themselves, forms in the marketplace, and which account shared them |
| `versions` | The last ten versions of every kept form, and together no more than the account has room |
| `invites` | Who invited whom to work on a form together. They end after 12 hours, or when the person answers |
| `badges`, `picks`, `settings` | Who is verified or blocked, which forms come first, and your message above the marketplace |
| `secrets` | The key that signs licenses. The server makes it at the first start |

**Make yourself the owner.** Make an account in the Hub like everybody else, then run this once in the SQL editor of your database, with your name in small letters:

```sql
UPDATE accounts SET owner = 1 WHERE low = 'your-name';
```

After that your account has a gold badge, Pro that never ends, room for 2000 forms and 100 MB, no limit of forms a day, and a tab **Owner**:

| Part | What you do there |
|---|---|
| People | Look through all accounts. Give or take the **verified badge**, give or end Pro, block somebody from sharing |
| Codes | Make codes for Pro to sell or give away, and withdraw one nobody has used |
| Forms | See what was reported. Hide it, show it again, or delete it |
| Message | Up to 200 characters that everybody reads above the marketplace |
| Numbers | Accounts, new ones this week, Pro, badges, forms, likes and how much room is used |

In the marketplace itself you see a star on every form: **pick** it, and it comes first for everybody. Your flag hides a form at once.

![The tab Owner](../docs/previews/owner.png)

**The verified badge** is the blue mark after a name, in the Hub and in the browser. It comes from the account that shared the form, so nobody gets one by writing a name or a check mark. People with a badge can share 30 forms a day, and reports alone do not hide their forms: you see them and decide.

**Blocking** takes everything of an account out of the marketplace and stops it from sharing. The person keeps their own forms and can still sign in, and when you undo it everything is back. Sharing without an account stays possible for everybody, with 10 forms a day.

**The key.** Programs check licenses with its public half, which `/api/key` shows and `MG_PRO_PUBLIC_KEY` in `src/pro.h` holds. The private half never leaves the database, so **keep a backup of the table `secrets`**: without it, copies of MeGUI that people already have accept no new licenses.

## Tell the Hub

Type the address into **Market > Address**, or put it into `src/pro.h` as `MG_MARKET` before you build, so everybody who gets your copy has it.

## What it does for safety

- A form is text of at most 64 KB. Shader code people wrote themselves and links to web pages are refused, and the Hub checks this again before it shows a form.
- 10 forms a day from one address. The address itself is not kept, only a hash of it.
- A form that 3 people report is hidden until you look at it, unless it is by somebody with a badge.
- After 8 wrong passwords for a name from one address, it has to wait a quarter of an hour. 5 new accounts a day from one address.
- 30 invitations a day from one account, and 20 can wait for one person. **An invitation by name goes through this server**, so whoever runs the server could join. For a form that nobody else may see, send the invitation yourself.
- Deleting an account deletes its forms, also those in the marketplace.
- MeGUI sends the token of an account only to the server that gave it.

`node test.mjs` runs its tests.
