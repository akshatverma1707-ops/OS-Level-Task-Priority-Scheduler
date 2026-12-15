// const $ = s => document.querySelector(s);
// let playing = null, locked = false;
// function toast(text) { if (!text) return; const box = $('#message'); box.textContent = text; box.style.display = 'block'; clearTimeout(toast.timer); toast.timer = setTimeout(() => box.style.display = 'none', 4000); }
// async function api(url, body) { const response = await fetch(url, body ? { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) } : {}); if (!response.ok) throw Error(await response.text()); return response.json(); }
// function render(s) {
//   // All values shown here come from the C++ scheduler's snapshot.
//   $('#active-policy').textContent = s.policy === 'fcfs' ? 'First come, first served' : 'Preemptive priority';
//   $('#clock').innerHTML = `${s.time} <small>ticks</small>`; $('#running').textContent = s.runningPids.length ? s.runningPids.map(id => `P${id}`).join(', ') : 'Idle'; $('#memory').innerHTML = `${s.used} <small>/ ${s.capacity}</small>`; $('#memory-bar').style.width = `${100 * s.used / s.capacity}%`; $('#completed').textContent = s.completed; $('#utilization').textContent = `${s.time ? Math.round(100 * s.busy / s.time) : 0}% of ticks had work`; $('#count').textContent = s.processes.length;
//   $('#empty').style.display = s.processes.length ? 'none' : 'block';
//   $('#rows').innerHTML = s.processes.map(p => `<tr><td>PID ${p.id}${p.parent ? ` <small>↳ ${p.parent}</small>` : ''}</td><td><span class="badge ${p.state}">${p.state}</span></td><td>${p.priority}</td><td>${p.remaining} / ${p.burst}</td><td>${p.memory}</td><td>${p.state === 'READY' || p.state === 'RUNNING' ? `<button class="row-btn" data-command="suspend ${p.id}">Suspend</button>` : ''}${p.state === 'SUSPENDED' ? `<button class="row-btn" data-command="resume ${p.id}">Resume</button>` : ''}${!['COMPLETED', 'TERMINATED'].includes(p.state) ? `<button class="row-btn" data-command="kill ${p.id}">Terminate</button>` : '—'}</td></tr>`).join('');
//   $('#resource-list').innerHTML = s.resources.length ? s.resources.map(r => `<div class="resource-item"><b>Resource ${r.id}</b> &nbsp; · &nbsp; ${r.owner ? `Held by PID ${r.owner}` : 'Available'} &nbsp; · &nbsp; Waiting: ${r.waiters.length ? r.waiters.map(x => `PID ${x}`).join(', ') : 'none'}</div>`).join('') : 'No resources created yet.';
//   const ticks = new Map(); s.timeline.forEach(t => { if (!ticks.has(t.time)) ticks.set(t.time, []); if (t.pid) ticks.get(t.time).push(`P${t.pid}`); }); $('#timeline').innerHTML = ticks.size ? [...ticks].map(([time, pids]) => `<div class="slice" title="Time ${time} to ${time + 1}"><b>${pids.join(' + ') || 'Idle'}</b><span>${time} - ${time + 1}</span></div>`).join('') : 'Run a tick to see the timeline.';
//   $('#events').innerHTML = s.events.length ? s.events.slice(-30).reverse().map(e => `<div class="event"><b>t = ${e.time}</b> PID ${e.pid} · ${e.description.replaceAll('_', ' ').toLowerCase()}</div>`).join('') : 'Your activity will appear here.';
// }
// async function command(cmd) { if (locked) return; locked = true; try { const r = await api('/api/command', { command: cmd }); render(r.state); if (cmd.startsWith('tick') && !r.state.processes.some(p => p.state === 'READY' || p.state === 'RUNNING')) stop(); const text = r.messages.join(' '); if (cmd === 'deadlock') { $('#deadlock').textContent = text; $('#deadlock').classList.toggle('danger', text === 'Deadlock detected.'); } else if (!cmd.startsWith('tick')) toast(text); } catch (e) { toast(`Error: ${e.message}`); stop(); } finally { locked = false; } }
// function stop() { if (playing) { clearInterval(playing); playing = null; } $('#play').textContent = 'Auto play'; }
// $('#tick').onclick = () => command('tick 1'); $('#play').onclick = () => { if (playing) { stop(); return; } $('#play').textContent = 'Pause'; playing = setInterval(() => command('tick 1'), 900); };
// $('#add-form').onsubmit = e => { e.preventDefault(); const f = new FormData(e.target); command(`add ${f.get('priority')} ${f.get('memory')} ${f.get('burst')}${f.get('parent') ? ' ' + f.get('parent') : ''}`); };
// $('#rows').onclick = e => { const b = e.target.closest('[data-command]'); if (b) command(b.dataset.command); };
// $('#resource-form').onsubmit = e => { e.preventDefault(); command(`resource ${new FormData(e.target).get('id')}`); };
// $('#request-form').onsubmit = e => { e.preventDefault(); const f = new FormData(e.target); command(`${e.submitter.value} ${f.get('pid')} ${f.get('id')}`); };
// $('#detect').onclick = () => command('deadlock');
// // A reset starts a new C++ process; do not overlap it with another command.
// $('#reset').onclick = async () => {
//   if (locked || !confirm('Reset the simulation and remove all processes and resources?')) return;
//   stop();
//   locked = true;
//   try {
//     const settings = { policy: $('#policy').value, memory: Number($('#capacity').value), slots: Number($('#slots').value) };
//     render((await api('/api/reset', settings)).state);
//     $('#deadlock').textContent = 'Create resources and request them for processes to explore deadlocks.';
//     $('#deadlock').classList.remove('danger');
//   } catch (error) {
//     toast(error.message);
//   } finally {
//     locked = false;
//   }
// };
// ['policy', 'capacity', 'slots'].forEach(id => {
//   $('#' + id).onchange = () => toast('Select Start fresh to apply these settings.');
// });
// api('/api/state').then(r => { render(r.state); $('#capacity').value = r.state.capacity; $('#slots').value = r.state.slots; $('#policy').value = r.state.policy; }).catch(e => toast(`Could not connect to the simulator: ${e.message}`));

const $ = s => document.querySelector(s);
let playing = null,
  locked = false;

function toast(text) {
  if (!text) return;
  const box = $('#message');
  box.textContent = text;
  box.style.display = 'block';
  clearTimeout(toast.timer);
  toast.timer = setTimeout(() => (box.style.display = 'none'), 4000);
}

async function api(url, body) {
  const response = await fetch(
    url,
    body
      ? {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(body),
      }
      : {}
  );
  if (!response.ok) throw Error(await response.text());
  return response.json();
}

function render(s) {
  // All values shown here come from the C++ scheduler's snapshot.
  $('#active-policy').textContent =
    s.policy === 'fcfs' ? 'First come, first served' : 'Preemptive priority';
  $('#clock').innerHTML = `${s.time} <small>ticks</small>`;
  $('#running').textContent = s.runningPids.length
    ? s.runningPids.map(id => `P${id}`).join(', ')
    : 'Idle';
  $('#memory').innerHTML = `${s.used} <small>/ ${s.capacity}</small>`;
  $('#memory-bar').style.width = `${(100 * s.used) / s.capacity}%`;
  $('#completed').textContent = s.completed;
  $('#utilization').textContent = `${s.time ? Math.round((100 * s.busy) / s.time) : 0
    }% of ticks had work`;
  $('#count').textContent = s.processes.length;
  $('#empty').style.display = s.processes.length ? 'none' : 'block';
  $('#rows').innerHTML = s.processes
    .map(
      p =>
        `<tr><td>PID ${p.id}${p.parent ? ` <small>↳ ${p.parent}</small>` : ''
        }</td><td><span class="badge ${p.state}">${p.state}</span></td><td>${p.priority
        }</td><td>${p.remaining} / ${p.burst}</td><td>${p.memory}</td><td>${p.state === 'READY' || p.state === 'RUNNING'
          ? `<button class="row-btn" data-command="suspend ${p.id}">Suspend</button>`
          : ''
        }${p.state === 'SUSPENDED'
          ? `<button class="row-btn" data-command="resume ${p.id}">Resume</button>`
          : ''
        }${!['COMPLETED', 'TERMINATED'].includes(p.state)
          ? `<button class="row-btn" data-command="kill ${p.id}">Terminate</button>`
          : '—'
        }</td></tr>`
    )
    .join('');
  $('#resource-list').innerHTML = s.resources.length
    ? s.resources
      .map(
        r =>
          `<div class="resource-item"><b>Resource ${r.id}</b> &nbsp; · &nbsp; ${r.owner ? `Held by PID ${r.owner}` : 'Available'
          } &nbsp; · &nbsp; Waiting: ${r.waiters.length
            ? r.waiters.map(x => `PID ${x}`).join(', ')
            : 'none'
          }</div>`
      )
      .join('')
    : 'No resources created yet.';

  const ticks = new Map();
  s.timeline.forEach(t => {
    if (!ticks.has(t.time)) ticks.set(t.time, []);
    if (t.pid) ticks.get(t.time).push(`P${t.pid}`);
  });
  $('#timeline').innerHTML = ticks.size
    ? [...ticks]
      .map(
        ([time, pids]) =>
          `<div class="slice" title="Time ${time} to ${time + 1}"><b>${pids.join(' + ') || 'Idle'
          }</b><span>${time} - ${time + 1}</span></div>`
      )
      .join('')
    : 'Run a tick to see the timeline.';

  $('#events').innerHTML = s.events.length
    ? s.events
      .slice(-30)
      .reverse()
      .map(
        e =>
          `<div class="event"><b>t = ${e.time}</b> PID ${e.pid
          } · ${e.description.replaceAll('_', ' ').toLowerCase()}</div>`
      )
      .join('')
    : 'Your activity will appear here.';
}

async function command(cmd) {
  if (locked) return;
  locked = true;
  try {
    const r = await api('/api/command', { command: cmd });
    render(r.state);
    if (
      cmd.startsWith('tick') &&
      !r.state.processes.some(p => p.state === 'READY' || p.state === 'RUNNING')
    )
      stop();
    const text = r.messages.join(' ');
    if (cmd === 'deadlock') {
      $('#deadlock').textContent = text;
      $('#deadlock').classList.toggle('danger', text === 'Deadlock detected.');
    } else if (!cmd.startsWith('tick')) toast(text);
  } catch (e) {
    toast(`Error: ${e.message}`);
    stop();
  } finally {
    locked = false;
  }
}

function stop() {
  if (playing) {
    clearInterval(playing);
    playing = null;
  }
  $('#play').textContent = 'Auto play';
}

$('#tick').onclick = () => command('tick 1');

$('#play').onclick = () => {
  if (playing) {
    stop();
    return;
  }
  $('#play').textContent = 'Pause';
  playing = setInterval(() => command('tick 1'), 900);
};

$('#add-form').onsubmit = e => {
  e.preventDefault();
  const f = new FormData(e.target);
  command(
    `add ${f.get('priority')} ${f.get('memory')} ${f.get('burst')}${f.get('parent') ? ' ' + f.get('parent') : ''
    }`
  );
};

$('#rows').onclick = e => {
  const b = e.target.closest('[data-command]');
  if (b) command(b.dataset.command);
};

$('#resource-form').onsubmit = e => {
  e.preventDefault();
  command(`resource ${new FormData(e.target).get('id')}`);
};

$('#request-form').onsubmit = e => {
  e.preventDefault();
  const f = new FormData(e.target);
  command(`${e.submitter.value} ${f.get('pid')} ${f.get('id')}`);
};

$('#detect').onclick = () => command('deadlock');

// A reset starts a new C++ process; do not overlap it with another command.
$('#reset').onclick = async () => {
  if (
    locked ||
    !confirm('Reset the simulation and remove all processes and resources?')
  )
    return;
  stop();
  locked = true;
  try {
    const settings = {
      policy: $('#policy').value,
      memory: Number($('#capacity').value),
      slots: Number($('#slots').value),
    };
    render((await api('/api/reset', settings)).state);
    $('#deadlock').textContent =
      'Create resources and request them for processes to explore deadlocks.';
    $('#deadlock').classList.remove('danger');
  } catch (error) {
    toast(error.message);
  } finally {
    locked = false;
  }
};

['policy', 'capacity', 'slots'].forEach(id => {
  $('#' + id).onchange = () =>
    toast('Select Start fresh to apply these settings.');
});

api('/api/state')
  .then(r => {
    render(r.state);
    $('#capacity').value = r.state.capacity;
    $('#slots').value = r.state.slots;
    $('#policy').value = r.state.policy;
  })
  .catch(e => toast(`Could not connect to the simulator: ${e.message}`));