require('dotenv').config();
require('./server');

const rssFetch = require('./modules/rssFetch');
const getOpenRouterResponse = require('./modules/openrouter');
const { sendMessage, getClient, shutdown } = require('./modules/discord');
const schedule = require('./modules/cron');

const SOURCES = [
    {
        name: 'Ars Technica',
        url: 'https://feeds.arstechnica.com/arstechnica/index'
    },
    {
        name: 'TechCrunch',
        url: 'https://techcrunch.com/feed/'
    },
    {
        name: 'Hacker News',
        url: 'https://hnrss.org/frontpage'
    }
];

const ARTICLES_PER_SOURCE = 5;
const CHANNEL_ID = process.env.CHANNEL_ID;

let running = false;

async function dailyRSS() {
    if (running) {
        console.log('Briefing already running; skipping.');
        return;
    }

    running = true;

    try {
        console.log('\\n========================================');
        console.log('JARVIS MORNING TECH NEWS');
        console.log('========================================');

        const allArticles = [];

        for (const source of SOURCES) {
            console.log(`Fetching ${source.name}...`);

            try {
                const articles = await rssFetch(source.url, ARTICLES_PER_SOURCE);

                console.log(`${source.name}: ${articles.length} articles`);

                for (const article of articles) {
                    allArticles.push({
                        ...article,
                        source: source.name
                    });
                }
            } catch (error) {
                console.error(`${source.name} RSS failed:`, error.message);
            }
        }

        if (!allArticles.length) {
            throw new Error('All RSS sources failed or returned no articles');
        }

        const batch = allArticles.map((article, index) => `
ARTICLE ${index + 1}
Source: ${article.source}
Title: ${article.title}
Content: ${article.content}
Link: ${article.link}
Date: ${article.date}
`).join('\\n-----------------------------\\n');

        const prompt = `
Prepare today's morning technology briefing from the supplied articles.

Begin naturally with:

"Good morning, sir. Here's today's technology briefing."

Requirements:
- Clearly introduce stories as "Article one", "Article two", etc.
- Cover the most important stories.
- Summarize what happened.
- Explain why important stories matter.
- Give more attention to significant stories.
- You may mention the publication/source when useful.
- Do not read URLs aloud.
- Use ONLY information supplied in the articles.
- Do not invent facts.
- Do not use markdown.
- Do not use bullet points.
- Make the response natural and engaging.
- Avoid repetitive phrasing.
- There is no artificial character limit. Use the length necessary
  for a useful briefing without unnecessary filler.
- Finish naturally with:
"That's your technology briefing for today, sir. Have a productive day."

ARTICLES:

${batch}
`;

        console.log(`Sending ${allArticles.length} articles in ONE request to OpenRouter...`);

        const briefing = await getOpenRouterResponse(prompt);

        console.log(`OpenRouter response: ${briefing.length} characters`);

        console.log('\\n--------------- BRIEFING ---------------\\n');
        console.log(briefing);
        console.log('\\n-----------------------------------------\\n');

        await sendMessage(
            CHANNEL_ID,
            `**JARVIS Tech Briefing**\n\n${briefing}`
        );

        console.log('Briefing sent to Discord.');
        console.log('========================================\\n');

    } catch (error) {
        console.error('dailyRSS failed:', error);
    } finally {
        running = false;
    }
}

async function main() {
    if (!process.env.DISCORD_TOKEN) {
        throw new Error('DISCORD_TOKEN is missing');
    }

    if (!process.env.CHANNEL_ID) {
        throw new Error('CHANNEL_ID is missing');
    }

    if (!process.env.OPENROUTER_API_KEY) {
        throw new Error('OPENROUTER_API_KEY is missing');
    }

    getClient();

    // Run the workflow immediately for local testing.
    if (process.argv.includes('--run-now')) {
        console.log('Manual run requested.');
        await dailyRSS();
        return;
    }

    // Every day at 06:00 India time.
    schedule(
        '0 6 * * *',
        dailyRSS,
        { timezone: 'Asia/Kolkata' }
    );

    console.log('========================================');
    console.log('JARVIS service ready');
    console.log('Schedule: 06:00 Asia/Kolkata');
    console.log('Sources: Ars Technica, TechCrunch, Hacker News');
    console.log(`Articles/source: ${ARTICLES_PER_SOURCE}`);
    console.log('Model: openrouter/free');
    console.log('Health: /healthz');
    console.log('========================================');
}

main().catch(error => {
    console.error('Startup failed:', error);
    process.exit(1);
});

process.on('SIGINT', () => {
    console.log('Shutting down...');
    shutdown();
    process.exit(0);
});

process.on('SIGTERM', () => {
    console.log('Shutting down...');
    shutdown();
    process.exit(0);
});
