// Run against the generated site, or set URL to verify an HTTPS release.
const assert = require('node:assert/strict');
const { spawn } = require('node:child_process');
const { once } = require('node:events');
const { webkit, chromium, firefox } = require('playwright');

let base = process.env.URL;
const styles = ['buttercup/', 'grove/', 'fridge/', 'dial/', 'picnic/'];
const errors = [];
const click = (p, label) => p.getByText(label, { exact: true }).first().click();
const stats = p => p.locator('.stats dd').allTextContents();

async function open(browser, width, height, scripts = true, timed = false) {
  const page = await browser.newPage({
    viewport: { width, height }, hasTouch: width < 1100, javaScriptEnabled: scripts,
    isMobile: browser.browserType() !== firefox && width < 1100
  });
  page.on('pageerror', e => errors.push(e.message));
  page.on('response', r => { if (r.status() >= 400) errors.push(r.status() + ' ' + r.url()); });
  page.setDefaultTimeout(14000);
  if (timed) await page.clock.install();
  return page;
}

async function layout(page) {
  const failures = await page.evaluate(async () => {
    await document.fonts.ready;
    await Promise.all([...document.images].filter(img => img.getClientRects().length).map(image => image.decode()));
    const found = [];
    if (document.body.scrollWidth > innerWidth + 1) found.push('horizontal overflow');
    for (const item of document.querySelectorAll('.dish, .option, button, .serving, label, .compare a, .compare summary')) {
      const r = item.getBoundingClientRect();
      if (r.width && (r.left < -1 || r.right > innerWidth+1)) found.push('clipped ' + item.textContent);
      if (r.width && (r.height < 43.9 || r.width < 43.9)) found.push('small target ' + item.textContent);
    }
    return found;
  });
  assert.deepEqual(failures, [], page.url() + ' ' + failures.join(', '));
}

async function compare(browser) {
  const p = await open(browser, 390, 844);
  await p.goto(base + '/guide/');
  await layout(p);
  assert.equal(await p.locator('.labels tbody tr').count(), 11);
  await click(p, 'Try all five designs');
  await layout(p);
  assert.deepEqual(await stats(p), ['731','64g','0g','53g', '749','40g','37g','49g', '419','31g','32g','16g', '307','18g','9g','22g']);
  await click(p, 'Whole pan');
  await p.locator('.dish').nth(1).click();
  await click(p, 'Use 10 eggs');
  assert.deepEqual(await stats(p), ['1880','113g','75g','125g']);
  await p.locator('.ingredients label').first().click();
  for (const [i, style] of styles.entries()) {
    await p.locator('.style-link').nth(i).click();
    await p.waitForLoadState('domcontentloaded');
    assert.equal(p.url(), base + '/compare/' + style + 'scramble-10-whole.html');
    assert.equal(await p.locator('.ingredients input').first().isChecked(), true);
    assert.deepEqual(await stats(p), ['1880','113g','75g','125g']);
    await layout(p);
  }
  await click(p, 'Eggs + feta');
  assert.doesNotMatch(await p.locator('.ingredients').innerText(), /water|rice/i);
  await click(p, 'Rice + feta');
  assert.doesNotMatch(await p.locator('#method').innerText(), /egg/i);
  await click(p, 'Just eggs');
  await p.getByRole('link', {name:'One fewer egg'}).click();
  assert.match(p.url(), /eggs-4-whole/);
  await click(p,'All meals');
  await p.locator('.dish').filter({hasText:'Chili & eggs'}).click();
  await click(p,'500 g');
  await click(p,'Mexican tuna');
  assert.deepEqual(await stats(p), ['715','46g','52g','30g']);
  assert.match(await p.locator('.ingredients').innerText(), /Saupiquet/);
  assert.equal(await p.locator('.overview img').getAttribute('src'), '/img/tuna-440.webp');
  await p.locator('.compare summary').click();
  assert.equal(await p.locator('.style-link:visible').count(),0);
  await p.locator('.compare summary').click();
  assert.equal(await p.locator('.style-link:visible').count(),5);
  assert.equal(p.url(),base+'/compare/picnic/chili-tuna-500-whole.html');
  await p.close();
}

async function timers(browser) {
  const p = await open(browser,390,844,true,true);
  await p.goto(base+'/');
  await p.locator('.dish').first().click();
  assert.equal(p.url(),base+'/buttercup/pork.html');
  assert.equal(await p.locator('.compare').count(),0);
  await click(p,'Designs');
  assert.equal(p.url(),base+'/compare/buttercup/pork.html');
  await click(p,'Use Buttercup');
  await click(p,'Steps');
  await click(p,'Cook mode');
  await click(p,'Next step');
  assert.match(await p.locator('#method li:visible').innerText(), /stack/i);
  await click(p,'Next step');
  await p.locator('.start:visible').click();
  const clock = p.locator('#clocks strong').first();
  assert.match(await clock.textContent(), /5:(30|29)/);
  await p.clock.fastForward(31000);
  await click(p,'Pause');
  const held = await clock.textContent();
  await p.clock.fastForward(90000);
  assert.equal(await clock.textContent(),held);
  await click(p,'+30s');
  assert.match(await clock.textContent(),/5:2[6789]/);
  await click(p,'Resume');
  await p.reload();
  await p.locator('#clocks strong').waitFor();
  await click(p, 'Enable chime');
  await p.clock.fastForward(335000);
  await p.getByText('Check now', {exact:true}).waitFor();
  await click(p,'+30s');
  assert.match(await p.locator('#updates').textContent(), /30 seconds added/);
  await p.clock.fastForward(31000);
  await click(p,'Dismiss');
  assert.equal(await p.locator('#dock').isVisible(),false);
  await click(p,'All meals');
  await p.locator('.dish').filter({hasText:'Chili & eggs'}).click();
  await click(p,'Kidney beans');
  await click(p,'Eggs + sausages');
  await click(p,'Cook mode');
  await p.locator('.start:visible').click();
  await click(p,'Next step');
  await p.locator('.start:visible').click();
  assert.equal(await p.locator('.clock').count(),2);
  await click(p,'Next step');
  await p.locator('.start:visible').click();
  assert.match(await p.locator('#notice').innerText(), /Two timers/);
  await p.locator('[data-op=stop]').first().click();
  await p.locator('.start:visible').click();
  assert.deepEqual(await p.locator('.readout span').allTextContents(),['Sausages','Fried eggs']);
  await p.clock.fastForward(185000);
  assert.equal(await p.locator('.done .readout span').innerText(),'Fried eggs');
  await click(p,'Dismiss');
  await click(p,'Stop');
  await click(p,'Previous');
  await click(p,'Exit');
  assert.equal(await p.locator('#method li:visible').count(),4);
  await p.close();
}

async function homeScreen(browser) {
  const p = await open(browser, 393, 852, true, true);
  await p.goto(base + '/');
  assert.equal(await p.locator('h1').innerText(),'Buttercup');
  assert.equal(await p.locator('.compare').count(),0);
  assert.equal(await p.locator('link[rel=manifest]').getAttribute('href'),'/buttercup/app.webmanifest');
  assert.equal(await p.locator('link[rel=apple-touch-icon]').getAttribute('href'),'/icons/buttercup-180.png');
  await click(p, 'Install');
  assert.match(await p.locator('#install:visible').innerText(), /Open as Web App/);
  assert.match(await p.locator('#install h2').innerText(),/Buttercup/);
  await p.locator('#install img').evaluate(image => image.decode());
  await click(p, 'Got it');
  assert.equal(await p.locator('#install').isVisible(), false);
  await click(p, 'Designs');
  for (const [i, style] of styles.entries()) {
    await p.locator('.style-link').nth(i).click();
    await p.waitForLoadState('domcontentloaded');
    assert.equal(p.url(), base + '/compare/' + style);
    await layout(p);
    const name = await p.locator('h1').innerText();
    const manifestPath = await p.locator('link[rel=manifest]').getAttribute('href');
    const manifest = await p.request.get(base + manifestPath);
    assert.ok(manifest.ok());
    assert.match(manifest.headers()['content-type'], /json|webmanifest/);
    const app = await manifest.json();
    assert.equal(app.start_url, '/' + style);
    assert.equal(app.name, name);
    assert.equal(app.display, 'standalone');
    assert.equal(app.scope, '/');
    const icon = await p.locator('link[rel=apple-touch-icon]').getAttribute('href');
    for (const file of [{src:icon,sizes:'180x180'}, ...app.icons]) {
      const png = await p.request.get(base + file.src);
      assert.equal(png.headers()['content-type'],'image/png');
      const buf = await png.body();
      assert.equal(buf.readUInt32BE(16) + 'x' + buf.readUInt32BE(20),file.sizes);
    }
  }
  await click(p,'Menemen');
  await click(p,'Whole pan');
  assert.deepEqual(await stats(p),['614','36g','18g','43g']);
  await click(p,'Use 10 eggs');
  await p.locator('.style-link').nth(3).click();
  assert.equal(p.url(),base+'/compare/dial/menemen-10-whole.html');
  await click(p,'Use For Two');
  assert.equal(p.url(),base+'/dial/menemen-10-whole.html');
  assert.deepEqual(await stats(p),['996','69g','20g','71g']);
  assert.match(await p.locator('.ingredients').innerText(),/400 g/);
  await click(p,'Steps');
  await click(p,'Cook mode');
  assert.equal(await p.locator('.compare').isVisible(),false);
  await click(p,'Next step');
  await p.locator('.start:visible').click();
  await p.clock.fastForward(245000);
  await click(p,'Dismiss');
  await click(p,'Next step');
  assert.match(await p.locator('#method li:visible').innerText(),/tomatoes/i);
  await click(p,'Exit');
  await click(p,'All meals');
  assert.equal(p.url(),base+'/dial/index-whole.html');
  await p.close();
}

async function read(browser, w, h, scripts) {
  const p = await open(browser,w,h,scripts);
  for (const style of styles) {
    await p.goto(base + '/compare/' + style);
    await layout(p);
    assert.equal(await p.locator('.dish').count(),4);
    await click(p, 'Menemen');
    await layout(p);
    await click(p, 'Use 10 eggs');
    await p.locator('.style-link[aria-current]').click();
    assert.equal(p.url(), base + '/compare/' + style + 'menemen-10.html');
    await click(p,'All meals');
    await p.locator('.dish').first().click();
    assert.match(await p.locator('#method').innerText(),/70 °C/);
    await layout(p);
    await click(p,'All meals');
    await p.locator('.dish').nth(1).click();
    await click(p,'Use 10 eggs');
    await layout(p);
    assert.equal(await p.locator('button.start:visible').count() > 0,scripts);
    await click(p,'Eggs + rice');
    assert.doesNotMatch(await p.locator('#method').innerText(),/feta/i);
    await click(p,'All meals');
    await p.locator('.dish').filter({hasText:'Chili & eggs'}).click();
    await click(p,'750 g');
    await click(p,'Eggs + sausages');
    await layout(p);
    assert.equal(await p.locator('#method li').count(),4);
  }
  await p.close();
}

(async () => {
  let server;
  try {
    if (!base) {
      server = spawn('python3',['-u','-m','http.server','0','--bind','127.0.0.1','--directory','build/site'],{stdio:['ignore','pipe','ignore']});
      const [line] = await once(server.stdout,'data');
      base = 'http://127.0.0.1:'+String(line).match(/port (\d+)/)[1];
    }
    for (const engine of [webkit,chromium,firefox]) {
      const b = await engine.launch();
      try {
        await homeScreen(b);
        await compare(b);
        await timers(b);
        if (engine === webkit) {
          await read(b,320,640,false);
          await read(b,1024,768,true);
        } else await read(b,1366,800,true);
        assert.deepEqual(errors,[]);
        console.log('PASS',engine.name(),b.version(),base);
      } finally { await b.close(); }
    }
  } finally { server?.kill(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
