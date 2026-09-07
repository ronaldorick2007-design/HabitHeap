const http = require('http');

const PORT = Number(process.env.PORT || 10000);

const server = http.createServer((req, res) => {
    if (req.url === '/healthz') {
        res.writeHead(200, { 'Content-Type': 'application/json' });
        res.end(JSON.stringify({
            status: 'ok',
            service: 'tech-news-openrouter',
            time: new Date().toISOString()
        }));
        return;
    }

    res.writeHead(404, { 'Content-Type': 'text/plain' });
    res.end('Not Found');
});

server.on('error', (error) => {
    if (error.code === 'EADDRINUSE') {
        console.error(`Port ${PORT} is already in use.`);
        process.exit(1);
    }

    console.error('Health server error:', error);
    process.exit(1);
});

server.listen(PORT, '0.0.0.0', () => {
    console.log(`Health server: http://localhost:${PORT}/healthz`);
});

module.exports = server;
