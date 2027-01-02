// shoot.js <chart.html> <out dir>: every plate as a picture, and all of them as one document
const { chromium } = require('playwright');
(async () => {
  const [page_, out] = process.argv.slice(2), b = await chromium.launch(), p = await b.newPage({ viewport: { width: 1600, height: 1460 }, deviceScaleFactor: 1.5 });
  await p.goto('file://' + page_), await p.evaluate(() => document.fonts.ready);
  for (const s of await p.$$('svg')) { const n = (await s.getAttribute('id')).slice(1).padStart(2, '0'); await s.screenshot({ path: `${out}/${n}.png` }); }
  await p.pdf({ path: `${out}/anatomy.pdf`, width: '1600px', height: '1460px', printBackground: true });
  await b.close();
})();
