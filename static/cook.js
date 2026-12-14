'use strict';

const $ = s => document.querySelector(s);
const dock = $('#dock');
const clocks = $('#clocks');
const notice = $('#notice');
const updates = $('#updates');
const steps = [...document.querySelectorAll('#method li')];
const startButtons = [...document.querySelectorAll('.start')];
const focusButton = $('#focus');
let current = 0, cooking = false, audio, lock, pending = false, interval;
let timers = [];

// A tab owns its timers. Normal navigation, including a design change, keeps the deadlines.
function read(key) {
  try { return JSON.parse(sessionStorage.getItem(key)) || []; }
  catch { return []; }
}
function save(key, values) {
  try { sessionStorage.setItem(key, JSON.stringify(values)); }
  catch { /* The open page still works in a browser with storage disabled. */ }
}

function unlockSound() {
  try {
    audio ??= new AudioContext();
    audio.resume().catch(() => {});
    const silent = audio.createBufferSource();
    silent.buffer = audio.createBuffer(1, 1, audio.sampleRate);
    silent.connect(audio.destination);
    silent.start();
  } catch { /* The visual prompt works independently. */ }
}

function chime() {
  if (!audio || audio.state !== 'running') return;
  for (const [i, hz] of [784, 988, 1175, 988].entries()) {
    const t = audio.currentTime + 0.24 * i;
    const gain = audio.createGain();
    const tone = audio.createOscillator();
    tone.frequency.value = hz;
    gain.gain.setValueAtTime(0, t);
    gain.gain.linearRampToValueAtTime(0.24, t + 0.018);
    gain.gain.exponentialRampToValueAtTime(0.0001, t + 0.44);
    tone.connect(gain).connect(audio.destination);
    tone.start(t);
    tone.stop(t + 0.45);
  }
}

function wantsLock() {
  return !document.hidden && (cooking || timers.some(t => !t.paused && !t.done));
}
async function wake() {
  if (!wantsLock()) {
    lock?.release().catch(() => {});
    lock = null;
  } else if (navigator.wakeLock && !lock && !pending) {
    pending = true;
    try {
      const token = await navigator.wakeLock.request('screen');
      token.addEventListener('release', () => { if (token === lock) lock = null; });
      if (wantsLock()) lock = token;
      else await token.release();
    } catch { /* Power saving may deny the request. */ }
    finally { pending = false; }
  }
}

function remaining(t) { return t.paused || Math.max(0, t.end - Date.now()); }
function update() {
  const ready = [];
  for (const [i,t] of timers.entries()) {
    const row = clocks.children[i];
    const ms = remaining(t);
    if (!ms && !t.done) {
      t.done = true;
      ready.push(t.name);
    }
    const seconds = Math.ceil(ms / 1000);
    const value = t.done ? 'Check now' : Math.floor(seconds/60) + ':' + String(seconds%60).padStart(2, '0');
    const display = row.querySelector('strong');
    if (display.textContent !== value) {
      display.textContent = value;
      row.querySelector('circle').setAttribute('stroke-dasharray', (100*ms/t.total) + ' 100');
    }
  }
  if (ready.length) {
    chime();
    updates.textContent = ready.join(' and ') + ' — check now';
    render();
  }
}

function sizeDock() {
  document.documentElement.style.setProperty('--dock', dock.offsetHeight + 'px');
}

function render() {
  clearInterval(interval);
  save('clocks', timers);
  dock.hidden = timers.length === 0;
  clocks.replaceChildren();
  notice.textContent = 'Keep this tab visible and sound on for the chime.';
  if (!audio && timers.some(t => !t.done)) {
    const enable = document.createElement('button');
    enable.textContent = 'Enable chime';
    enable.onclick = () => {
      unlockSound();
      notice.textContent = audio ? 'Keep this tab visible and sound on for the chime.' : 'Sound unavailable. Watch the timer.';
      sizeDock();
    };
    notice.replaceChildren('Timer restored. ', enable);
  }
  for (const t of timers) {
    const row = document.createElement('div');
    row.className = 'clock' + (t.done ? ' done' : t.paused ? ' paused' : '');
    row.innerHTML = '<div class="readout"><svg viewBox="0 0 100 100" aria-hidden="true"><circle cx="50" cy="50" r="46" pathLength="100"/></svg><span></span><strong role="timer"></strong></div>' +
      '<div class="controls"><button data-op="pause">Pause</button><button data-op="add">+30s</button><button data-op="stop">Stop</button></div>';
    row.querySelector('span').textContent = t.name;
    const pause = row.querySelector('[data-op=pause]');
    pause.hidden = t.done;
    if (t.paused) pause.textContent = 'Resume';
    if (t.done) row.querySelector('[data-op=stop]').textContent = 'Dismiss';
    for (const btn of row.querySelectorAll('button')) {
      btn.setAttribute('aria-label', btn.textContent + ' · ' + t.name);
      btn.onclick = () => {
        unlockSound();
        const ms = remaining(t);
        if (btn.dataset.op === 'stop') timers = timers.filter(other => other !== t);
        else if (btn.dataset.op === 'add') {
          if (t.paused) t.paused += 30000;
          else t.end = Date.now() + ms + 30000;
          t.total = Math.max(t.total, ms + 30000);
          t.done = false;
        } else if (t.paused) {
          t.end = Date.now() + t.paused;
          t.paused = 0;
        } else t.paused = ms;
        const index = timers.indexOf(t);
        const change = index === -1 ? 'stopped' : btn.dataset.op === 'add' ?
          '30 seconds added' : t.paused ? 'paused' : 'resumed';
        updates.textContent = t.name + ' — ' + change;
        render();
        if (index >= 0) clocks.children[index].querySelector('[data-op=' + btn.dataset.op + ']')?.focus({preventScroll:true});
        else startButtons.find(b => b.dataset.timer === t.name)?.focus({preventScroll:true});
      };
    }
    clocks.appendChild(row);
  }
  for (const button of startButtons) {
    button.disabled = timers.some(t => t.name === button.dataset.timer);
    button.classList.toggle('running', button.disabled);
    if (button.disabled) button.setAttribute('aria-label', button.dataset.timer + ' timer below');
    else button.removeAttribute('aria-label');
  }
  sizeDock();
  if (timers.some(t => !t.done && !t.paused)) interval = setInterval(update, 250);
  update();
  wake();
}

for (const button of startButtons) {
  button.onclick = () => {
    if (timers.length === 2) {
      notice.textContent = updates.textContent = 'Two timers are open. Stop or dismiss one to start another.';
      return;
    }
    unlockSound();
    const total = Number(button.dataset.seconds) * 1000;
    const name = button.dataset.timer;
    timers.push({name, end: Date.now() + total, total, paused: 0, done: false});
    updates.textContent = name + ' timer started';
    render();
  };
}

new ResizeObserver(sizeDock).observe(dock);

function restore() {
  timers = read('clocks').filter(t => t.end > Date.now() - 3600000 || t.paused);
  render();
  const checks = read('checked');
  for (const input of document.querySelectorAll('.ingredients input')) {
    input.checked = checks.includes(input.parentElement.textContent);
  }
}
restore();
window.addEventListener('pageshow', event => { if (event.persisted) restore(); });
window.addEventListener('pagehide', () => { clearInterval(interval); lock?.release().catch(() => {}); });
document.addEventListener('visibilitychange', () => { if (!document.hidden) update(); wake(); });
document.addEventListener('change', event => {
  if (!event.target.matches('.ingredients input')) return;
  const checks = new Set(read('checked'));
  const key = event.target.parentElement.textContent;
  if (event.target.checked) checks.add(key);
  else checks.delete(key);
  save('checked', [...checks]);
});

if (focusButton) {
  const nav = document.createElement('div');
  nav.className = 'focus-nav';
  nav.innerHTML = '<button class="prev">Previous</button><button class="next">Next step</button>';
  $('#method').appendChild(nav);
  const title = $('.method-head h2');
  const previous = $('.prev');
  const next = $('.next');
  function show(index) {
    current = index;
    for (const [i,step] of steps.entries()) step.hidden = cooking && i !== index;
    title.textContent = cooking ? 'Step ' + (index + 1) + ' of ' + steps.length : 'Steps';
    previous.disabled = !current;
    next.textContent = current === steps.length - 1 ? 'Finish' : 'Next step';
    if (cooking) {
      updates.textContent = title.textContent + '. ' + steps[current].querySelector('h3').textContent;
      window.scrollTo(0,0);
    }
  }
  function toggle() {
    cooking = !cooking;
    if (cooking) {
      const active = steps.findIndex(step => step.querySelector('.running'));
      if (active >= 0) current = active;
      unlockSound();
    }
    document.body.classList.toggle('cooking', cooking);
    focusButton.textContent = cooking ? 'Exit' : 'Cook mode';
    show(current);
    if (!cooking) {
      focusButton.focus({preventScroll:true});
      steps[current].scrollIntoView({block:'center'});
    }
    wake();
  }
  focusButton.onclick = toggle;
  previous.onclick = () => show(current - 1);
  next.onclick = () => current === steps.length - 1 ? toggle() : show(current + 1);
  document.addEventListener('keydown', event => {
    if (event.key === 'Escape' && cooking) toggle();
  });
}
