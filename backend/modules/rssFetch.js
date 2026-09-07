const Parser = require('rss-parser');

const parser = new Parser({
    timeout: 15000
});

async function rssFetch(url, limit = 5) {
    const feed = await parser.parseURL(url);

    return feed.items.slice(0, limit).map(item => ({
        title: item.title || '',
        content: item.contentSnippet || item.content || item.description || '',
        link: item.link || '',
        date: item.isoDate || item.pubDate || '',
        id: item.guid || item.id || item.link || ''
    }));
}

module.exports = rssFetch;
