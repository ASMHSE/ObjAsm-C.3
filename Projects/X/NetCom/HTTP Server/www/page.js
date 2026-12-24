// Refreshes the time and the status of the server
const rows = [
  ['Running for', s => s.uptime + ' s'],
  ['Open HTTP connections', s => s.connections.http],
  ['Open HTTPS connections', s => s.connections.https],
  ['Requests', s => s.requests.total],
  ['Failed requests', s => s.requests.failed],
  ['Bytes received', s => s.bytes.received],
  ['Bytes sent', s => s.bytes.sent],
  ['Worker threads', s => s.workers]
];
const table = document.getElementById('status');
const cells = rows.map(([name]) => {
  const row = table.insertRow();
  const head = document.createElement('th');
  head.textContent = name;
  row.append(head);
  return row.insertCell();
});

async function refresh() {
  try {
    const time = await fetch('/time');
    document.getElementById('time').textContent = await time.text();
    const status = await (await fetch('/status')).json();
    rows.forEach(([, value], i) => cells[i].textContent = value(status));
  } catch {
    cells.forEach(cell => cell.textContent = '-');
    document.getElementById('time').textContent = 'The server does not answer';
  }
}
refresh();
setInterval(refresh, 2000);
