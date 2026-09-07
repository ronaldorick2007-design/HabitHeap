const { Client, GatewayIntentBits } = require('discord.js');

let client;
let readyPromise;

function getClient() {
    if (client) return client;

    const token = process.env.DISCORD_TOKEN;
    if (!token) throw new Error('DISCORD_TOKEN is missing');

    client = new Client({
        intents: [GatewayIntentBits.Guilds]
    });

    readyPromise = new Promise((resolve, reject) => {
        client.once('ready', () => {
            console.log(`Discord: logged in as ${client.user.tag}`);
            resolve();
        });

        client.once('error', reject);
    });

    client.login(token).catch(error => {
        console.error('Discord login failed:', error.message);
    });

    return client;
}

async function sendMessage(channelId, content) {
    if (!channelId) throw new Error('CHANNEL_ID is missing');

    const discord = getClient();
    await readyPromise;

    const channel = await discord.channels.fetch(channelId);

    if (!channel) {
        throw new Error('Discord channel not found');
    }

    if (!channel.isTextBased()) {
        throw new Error('Configured Discord channel is not text-based');
    }

    // Discord normal message limit is 2000 characters.
    // This splits the final Gemini output without rewriting it.
    const MAX_LENGTH = 2000;

    const chunks = [];
    for (let i = 0; i < content.length; i += MAX_LENGTH) {
        chunks.push(content.slice(i, i + MAX_LENGTH));
    }

    for (const chunk of chunks) {
        await channel.send(chunk);
    }

    return chunks.length;
}

function shutdown() {
    if (client) client.destroy();
}

module.exports = {
    getClient,
    sendMessage,
    shutdown
};
