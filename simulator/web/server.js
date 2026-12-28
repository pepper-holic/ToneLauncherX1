// Serves source/main/web with a fake controller:  node simulator/web/server.js
const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = 8123;
const WEB_ROOT = path.join(__dirname, '../../source/main/web');
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.css': 'text/css', '.ico': 'image/x-icon' };

http.createServer((request, response) => {
    // file name only, so nothing outside of the two folders can be served
    const name = path.basename(new URL(request.url, 'http://localhost').pathname) || 'index.html';
    const file = path.join(name === 'fake_ws.js' ? __dirname : WEB_ROOT, name);

    fs.readFile(file, (error, content) => {
        if (error) {
            response.writeHead(404).end();
            return;
        }
        if (name === 'index.html') {
            content = content.toString().replace('<script src="backup.js"', '<script src="fake_ws.js"></script>\n  <script src="backup.js"');
        }
        response.writeHead(200, { 'Content-Type': TYPES[path.extname(name)] || 'application/octet-stream', 'Cache-Control': 'no-store' }).end(content);
    });
}).listen(PORT, '127.0.0.1', () => console.log(`http://localhost:${PORT}`));
