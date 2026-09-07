# Tech News JARVIS — Live/Render Ready

## Local test

```bash
npm install
cp .env.example .env
npm run run-now
```

The workflow:
1. Fetches up to 5 articles from Ars Technica.
2. Fetches up to 5 from TechCrunch.
3. Fetches up to 5 from Hacker News.
4. Sends all articles in ONE request to OpenRouter using `openrouter/free`.
5. Generates a JARVIS-style morning briefing.
6. Sends the complete briefing to Discord, split only if Discord's 2000-character message limit requires it.

No AI output is trimmed or rewritten by JavaScript.

## Scheduled mode

```bash
npm start
```

Runs daily at **06:00 Asia/Kolkata**.

## Health

```text
http://localhost:10000/healthz
```

## Environment

Copy `.env.example` to `.env` and set:

```env
DISCORD_TOKEN=...
CHANNEL_ID=...
OPENROUTER_API_KEY=...
```

Never commit `.env`.
