// Fetch helper — sends a GET request and returns the response text
async function get(path) {
    const res = await fetch(path);
    return res.text();
}

get('/api/board').then(name => {
    document.title = name;
    document.getElementById('board-title').textContent = name + ' Control Panel';
});

fetch('/api/pins')
    .then(r => r.json())
    .then(pins => {
        const tbody = document.querySelector('#pins-table tbody');
        pins.forEach(p => {
            let status;
            if (p.onboard)        status = `<span class="pin-tag pin-onboard">${p.onboard}</span>`;
            else if (p.reserved)  status = `<span class="pin-tag pin-reserved">${p.reserved}</span>`;
            else if (p.output)    status = `<span class="pin-tag pin-active">Output active</span>`;
            else                  status = `<span class="pin-tag pin-free">Available</span>`;

            const tr = document.createElement('tr');
            tr.innerHTML =
                `<td>${p.pin}</td>` +
                `<td>${p.label}</td>` +
                `<td class="pin-caps">${p.capabilities || '—'}</td>` +
                `<td>${status}</td>`;
            tbody.appendChild(tr);
        });
    });

function formatBytes(b) {
    if (b >= 1048576) return (b / 1048576).toFixed(1) + ' MB';
    if (b >= 1024) return (b / 1024).toFixed(1) + ' KB';
    return b + ' B';
}

function updateMonitoring() {
    fetch('/api/monitoring')
        .then(r => r.json())
        .then(rows => {
            const tbody = document.querySelector('#monitoring-table tbody');
            tbody.innerHTML = '';
            rows.forEach(r => {
                const tr = document.createElement('tr');
                tr.innerHTML =
                    `<td>${r.resource}</td>` +
                    `<td>${formatBytes(r.used)}</td>` +
                    `<td>${r.used_pct}%</td>` +
                    `<td>${formatBytes(r.free)}</td>` +
                    `<td>${r.free_pct}%</td>` +
                    `<td>${formatBytes(r.total)}</td>`;
                tbody.appendChild(tr);
            });
        })
        .catch(err => {
            const tbody = document.querySelector('#monitoring-table tbody');
            tbody.innerHTML = `<tr><td colspan="6">Error: ${err.message}</td></tr>`;
        });
}

updateMonitoring();
setInterval(updateMonitoring, 5000);

function updateBme680() {
    fetch('/api/bme680/monitor')
        .then(r => r.json())
        .then(data => {
            const tbody = document.querySelector('#bme680-table tbody');
            if (!data.ok) {
                tbody.innerHTML = '<tr><td colspan="3">Sensor not available — check wiring</td></tr>';
                return;
            }
            const rows = [
                ['Temperature', data.temperature.toFixed(1), '°C'],
                ['Humidity',    data.humidity.toFixed(1),    '%'],
                ['Pressure',    data.pressure.toFixed(1),    'hPa'],
                ['Gas',         data.gas_kohm.toFixed(1),    'kΩ'],
                ['Altitude',    data.altitude.toFixed(1),    'm'],
            ];
            tbody.innerHTML = '';
            rows.forEach(([param, val, unit]) => {
                const tr = document.createElement('tr');
                tr.innerHTML = `<td>${param}</td><td>${val}</td><td>${unit}</td>`;
                tbody.appendChild(tr);
            });
        })
        .catch(err => {
            const tbody = document.querySelector('#bme680-table tbody');
            tbody.innerHTML = `<tr><td colspan="3">Error: ${err.message}</td></tr>`;
        });
}

updateBme680();
setInterval(updateBme680, 5000);

// Query-parameter definitions for endpoints that need user input.
// Key = path, value = comma-separated "name:placeholder" pairs.
// Kept here (not fetched from the server) so inputs always render correctly.
const ENDPOINT_PARAMS = {
    '/api/user-led/custom': 'r:0-255,g:0-255,b:0-255',
    '/api/user-led/brightness': 'value:0-255',
};

fetch('/api/help')
    .then(r => r.json())
    .then(endpoints => {
        const tbody = document.querySelector('#endpoints-table tbody');
        endpoints.forEach(e => {
            const tr = document.createElement('tr');

            // Build the action cell: optional inputs + send button + response area
            const paramStr = ENDPOINT_PARAMS[e.path] || '';
            const paramList = paramStr ? paramStr.split(',') : [];
            const inputs = paramList.map(p => {
                const [name, hint] = p.split(':');
                return `<input class="param-input" data-param="${name}" placeholder="${name}: ${hint || ''}">`;
            }).join('');

            tr.innerHTML =
                `<td><code>${e.method}</code></td>` +
                `<td class="td-path"><code>${e.path}</code></td>` +
                `<td>${e.description}</td>` +
                `<td class="td-options">${inputs}</td>` +
                `<td class="td-send"><button class="send-btn">Send</button></td>` +
                `<td class="td-response"><pre class="response-preview"></pre></td>`;

            tr.querySelector('.send-btn').addEventListener('click', () => {
                const inputEls = tr.querySelectorAll('.param-input');
                let url = e.path;
                if (inputEls.length) {
                    const qs = Array.from(inputEls)
                        .map(el => `${el.dataset.param}=${encodeURIComponent(el.value)}`)
                        .join('&');
                    url += '?' + qs;
                }
                const preview = tr.querySelector('.response-preview');
                preview.textContent = '…';
                fetch(url)
                    .then(r => r.text())
                    .then(text => {
                        try { preview.textContent = JSON.stringify(JSON.parse(text), null, 2); }
                        catch { preview.textContent = text; }
                        // Refresh the relevant live table when triggered from API panel
                        if (e.path === '/api/monitoring') updateMonitoring();
                        if (e.path === '/api/bme680/monitor') updateBme680();
                    })
                    .catch(err => { preview.textContent = 'Error: ' + err.message; });
            });

            tbody.appendChild(tr);
        });
    });

// ── README renderer ───────────────────────────────────────────────────────

function renderMarkdown(md) {
    const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
    const inline = s => esc(s)
        .replace(/`([^`]+)`/g, '<code>$1</code>')
        .replace(/\*\*([^*]+)\*\*/g, '<strong>$1</strong>')
        .replace(/\[([^\]]+)\]\(([^)]+)\)/g, '<a href="$2" target="_blank">$1</a>');

    const lines = md.split('\n');
    let html = '';
    let i = 0;

    while (i < lines.length) {
        const line = lines[i];

        // Fenced code block (handles indented fences too)
        if (line.trimStart().startsWith('```')) {
            const lang = line.trimStart().slice(3).trim();
            let code = '';
            i++;
            while (i < lines.length && !lines[i].trimStart().startsWith('```')) {
                code += esc(lines[i]) + '\n';
                i++;
            }
            html += `<pre><code>${code.trimEnd()}</code></pre>`;
            i++;
            continue;
        }

        // ATX heading
        const hm = line.match(/^(#{1,6}) (.+)/);
        if (hm) {
            const lvl = hm[1].length;
            html += `<h${lvl} class="md-h">${inline(hm[2])}</h${lvl}>`;
            i++; continue;
        }

        // Horizontal rule
        if (/^-{3,}$/.test(line.trim())) {
            html += '<hr class="md-hr">';
            i++; continue;
        }

        // Table (next line must be a separator row)
        if (line.startsWith('|') && i + 1 < lines.length && /^\|[-| :]+\|$/.test(lines[i + 1].trim())) {
            const cols = row => row.split('|').slice(1, -1).map(c => c.trim());
            html += '<div class="scroll-x"><table>';
            html += `<thead><tr>${cols(line).map(c => `<th>${inline(c)}</th>`).join('')}</tr></thead><tbody>`;
            i += 2;
            while (i < lines.length && lines[i].startsWith('|')) {
                html += `<tr>${cols(lines[i]).map(c => `<td>${inline(c)}</td>`).join('')}</tr>`;
                i++;
            }
            html += '</tbody></table></div>';
            continue;
        }

        // Ordered list
        if (/^\d+\. /.test(line)) {
            html += '<ol>';
            while (i < lines.length && /^\d+\. /.test(lines[i])) {
                html += `<li>${inline(lines[i].replace(/^\d+\. /, ''))}</li>`;
                i++;
            }
            html += '</ol>';
            continue;
        }

        // Unordered list
        if (/^[*\-] /.test(line)) {
            html += '<ul>';
            while (i < lines.length && /^[*\-] /.test(lines[i])) {
                html += `<li>${inline(lines[i].replace(/^[*\-] /, ''))}</li>`;
                i++;
            }
            html += '</ul>';
            continue;
        }

        // Blank line
        if (line.trim() === '') { i++; continue; }

        // Paragraph
        html += `<p>${inline(line)}</p>`;
        i++;
    }

    return html;
}

fetch('/README.md')
    .then(r => { if (!r.ok) throw new Error(); return r.text(); })
    .then(md => { document.getElementById('readme-content').innerHTML = renderMarkdown(md); })
    .catch(() => {
        document.getElementById('readme-content').innerHTML =
            '<p class="readme-missing">README not available — upload the filesystem to include it.</p>';
    });
