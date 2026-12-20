// QR code matrix (rows of 0/1, as JSON) for a URL, with the generator bundled in npm. Usage: node qr.js <url>
const path = require('path'), npm = require('fs').realpathSync(require('child_process').execSync('command -v npm', {shell: '/bin/sh'}).toString().trim());
const V = path.join(path.dirname(npm), '../node_modules/qrcode-terminal/vendor/QRCode');
const QR = require(V), EC = require(path.join(V, 'QRErrorCorrectLevel'));
const q = new QR(-1, EC.M); q.addData(process.argv[2]); q.make();
const n = q.getModuleCount();
console.log(JSON.stringify([...Array(n)].map((_, r) => [...Array(n)].map((_, c) => q.isDark(r, c) ? 1 : 0))));
