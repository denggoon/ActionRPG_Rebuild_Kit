import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const planning = path.join(root, 'Docs', 'Planning');
const markdown = fs.readFileSync(path.join(planning, 'IMPLEMENTATION_CANDIDATES.md'), 'utf8');
const escape = value => value.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;').replaceAll('"', '&quot;');
const sources = [];
const sourceIds = new Map();
let referenceCount = 0;

function inline(value) {
  const links = [];
  const prepared = value.replace(/\[([^\]]+)\]\(<?([^\n)]+?)>?\)/g, (_, label, destination) => {
    let html;
    const source = destination.match(/^(.*\.txt):(\d+)$/);
    if (source) {
      const sourcePath = path.resolve(source[1]);
      if (!sourceIds.has(sourcePath)) {
        sourceIds.set(sourcePath, sources.length);
        sources.push({ name: path.basename(sourcePath), text: fs.readFileSync(sourcePath, 'utf8') });
      }
      const id = sourceIds.get(sourcePath);
      const line = Number(source[2]);
      if (line < 1 || line > sources[id].text.split(/\r?\n/).length) {
        throw new Error(`근거 줄 위치를 확인하세요: ${sourcePath}:${line}`);
      }
      referenceCount += 1;
      html = `<button class="reference" data-source="${id}" data-line="${line}">${escape(label)}</button>`;
    } else {
      const target = path.isAbsolute(destination) ? destination : path.resolve(planning, decodeURI(destination));
      const relative = path.relative(planning, target).replaceAll('\\', '/');
      html = `<a href="${encodeURI(relative)}">${escape(label)}</a>`;
    }
    links.push(html);
    return `@@LINK${links.length - 1}@@`;
  });
  return escape(prepared).replace(/@@LINK(\d+)@@/g, (_, index) => links[Number(index)]);
}

const groups = [];
let group;
for (const line of markdown.split(/\r?\n/)) {
  if (line.startsWith('## ')) {
    group = { title: line.slice(3), lines: [], cards: [] };
    groups.push(group);
  } else if (group && line.startsWith('| ') && !line.startsWith('| 후보 ')) {
    const columns = line.split('|').slice(1, -1).map(value => value.trim());
    if (columns.length >= 3) {
      group.cards.push(columns);
    }
  } else if (group && !line.startsWith('|')) {
    group.lines.push(line);
  }
}

const memo = fs.readFileSync(path.join(root, 'Docs', 'DEVELOPMENT_MEMO.md'), 'utf8');
const pending = memo.split('## 미착수')[1]?.split(/^## /m)[0] ?? '';
const memoCards = pending.split(/\r?\n/).filter(line => line.startsWith('- ')).map(line => {
  const text = line.slice(2);
  const separator = text.indexOf(':');
  const title = separator < 0 ? text : text.slice(0, separator);
  const description = separator < 0 ? text : text.slice(separator + 1).trim();
  return [title, '[사용자가 직접 추가한 개발 메모](../DEVELOPMENT_MEMO.md). 기획 원문에서 가져온 항목과 구분합니다.', '사용자 요청 메모 · 미착수', description];
});
groups.unshift({ title: '사용자가 추가한 구현 요소', lines: [], cards: memoCards });
const filterLabels = ['추가 메모', '기반 기능', '게임 특징', '확장 기능'];
const candidateGroups = groups.filter(item => item.cards.length);
const total = candidateGroups.reduce((count, item) => count + item.cards.length, 0);
function prose(lines) {
  let output = '';
  let list = false;
  for (const line of lines) {
    if (line.startsWith('- ')) {
      if (!list) { output += '<ul>'; list = true; }
      output += `<li>${inline(line.slice(2))}</li>`;
    } else {
      if (list) { output += '</ul>'; list = false; }
      if (line.trim()) { output += `<p>${inline(line)}</p>`; }
    }
  }
  return output + (list ? '</ul>' : '');
}

let number = 0;
const content = groups.map((item, index) => {
  if (!item.cards.length) {
    return `<details class="notes" ${item.title === '추천 진행안' ? 'open' : ''}><summary>${escape(item.title)}</summary><div class="prose">${prose(item.lines)}</div></details>`;
  }
  const category = candidateGroups.indexOf(item);
  const cards = item.cards.map(columns => {
    number += 1;
    return `<article class="card" data-category="${category}"><header><span class="number">${String(number).padStart(2, '0')}</span><h3>${escape(columns[0])}</h3></header><div class="card-body">${columns.length === 4 ? `<div><h4>현재 구현과 연결</h4><p>${inline(columns[2])}</p></div><div><h4>제안하는 첫 범위</h4><p>${inline(columns[3])}</p></div>` : `<div><h4>선행 조건과 첫 검증 제안</h4><p>${inline(columns[2])}</p></div>`}</div><details class="evidence"><summary>기획 근거 · 문서 속 위치</summary><div>${inline(columns[1])}</div></details></article>`;
  }).join('');
  return `<section class="candidate-section" id="group-${index}" data-category="${category}"><div class="section-title"><h2>${escape(item.title)}</h2><span>${item.cards.length}개 후보</span></div><div class="grid">${cards}</div><div class="prose">${prose(item.lines)}</div></section>`;
}).join('');

const data = JSON.stringify(sources).replaceAll('<', '\\u003c');
const html = `<!doctype html>
<html lang="ko"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>MMO · 기획 기반 구현 후보</title>
<style>
:root{color-scheme:light;--ink:#172d35;--muted:#596d74;--paper:#f4f5ef;--line:#dbe2de;--teal:#137168}*{box-sizing:border-box}body{margin:0;background:var(--paper);color:var(--ink);font:15px/1.8 "Malgun Gothic","Apple SD Gothic Neo",sans-serif}button,input{font:inherit}button,a,summary{touch-action:manipulation}button{cursor:pointer}a{color:var(--teal);text-underline-offset:3px}.top{background:#142e36;color:#edf5f1;padding:48px max(24px,calc((100vw - 1180px)/2)) 40px;border-bottom:5px solid #b5bd87}.eyebrow{color:#b8ccba;font-size:12px;letter-spacing:.18em;font-weight:700}h1{font-size:clamp(28px,4vw,44px);letter-spacing:-.05em;margin:10px 0 14px;line-height:1.3}.intro{max-width:820px;color:#c5d4d5;margin:0}.meta{display:flex;gap:24px;flex-wrap:wrap;margin-top:26px;font-size:13px;color:#dce7de}.meta strong{color:#d5dfb4;font-size:20px;margin-right:5px}main{max-width:1228px;margin:auto;padding:24px}.toolbar{position:sticky;top:0;z-index:2;background:#f4f5eff5;backdrop-filter:blur(12px);padding:16px 0;display:flex;gap:12px;flex-wrap:wrap;align-items:center;border-bottom:1px solid var(--line);margin-bottom:20px}input{min-width:230px;flex:1;border:1px solid #bccbc5;border-radius:8px;background:white;padding:10px 14px;color:var(--ink)}.filters{display:flex;gap:6px;flex-wrap:wrap}.filter,.print{border:1px solid var(--line);background:white;border-radius:7px;padding:8px 12px;color:var(--ink)}.filter[aria-pressed=true]{background:var(--ink);color:white;border-color:var(--ink)}button:focus-visible,a:focus-visible,summary:focus-visible,input:focus-visible{outline:3px solid #d18e39;outline-offset:3px}.status{font-size:13px;color:var(--muted);margin-bottom:18px}.notes{background:#eaf0e9;border:1px solid var(--line);border-radius:8px;margin:12px 0;padding:12px 18px}.notes summary{font-weight:700;cursor:pointer}.prose{font-size:14px;color:var(--muted)}.prose ul{padding-left:20px}.prose li{margin:8px 0}.section-title{display:flex;justify-content:space-between;align-items:center;margin:36px 0 14px;gap:12px}.section-title h2{font-size:22px;letter-spacing:-.04em;margin:0}.section-title span{font-size:12px;color:var(--muted);white-space:nowrap}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px}.card{background:white;border:1px solid var(--line);border-radius:10px;overflow:hidden;box-shadow:0 3px 10px #172d3505}.card header{padding:18px 20px 12px;display:flex;align-items:baseline;gap:12px}.number{font-size:12px;color:var(--teal);font-weight:700}.card h3{margin:0;font-size:19px;line-height:1.5;letter-spacing:-.03em}.card-body{padding:0 20px 18px}.card h4{font-size:11px;letter-spacing:.05em;color:var(--teal);margin:12px 0 3px}.card p{font-size:14px;margin:0;overflow-wrap:anywhere}.evidence{border-top:1px solid var(--line);background:#f8faf7;padding:10px 20px;font-size:12px}.evidence summary{cursor:pointer;font-weight:700;color:#45645c}.evidence>div{padding:12px 0 3px;overflow-wrap:anywhere}.reference{display:inline;text-align:left;color:#176c62;background:none;border:0;border-bottom:1px dotted #7eaaa0;padding:0;line-height:1.8;font-size:inherit;overflow-wrap:anywhere}.reference:hover{background:#dceee6}.empty{padding:48px;text-align:center;color:var(--muted)}[hidden]{display:none!important}footer{padding:28px 0;font-size:12px;color:var(--muted);border-top:1px solid var(--line);margin-top:32px}dialog{border:1px solid #8ea9a0;border-radius:12px;width:min(1020px,94vw);max-height:88vh;padding:0;color:var(--ink);background:#fafbf8}dialog::backdrop{background:#10272dc9} .dialog-head{position:sticky;top:0;background:#edf2eb;z-index:1;padding:14px 20px;display:flex;align-items:center;justify-content:space-between;gap:12px;border-bottom:1px solid var(--line)}.dialog-head strong{display:block;font-size:14px;overflow-wrap:anywhere}.dialog-head span{font-size:12px;color:var(--muted)}.close{background:white;border:1px solid #bbc9c1;border-radius:6px;padding:6px 14px;white-space:nowrap}.source-lines{padding:16px 12px;font:13px/1.9 Consolas,"Malgun Gothic",monospace;white-space:pre-wrap;overflow-wrap:anywhere}.source-line{display:block;padding:1px 10px 1px 60px;position:relative;min-height:25px}.source-line::before{content:attr(data-line);position:absolute;left:0;width:45px;text-align:right;color:#92a29b}.source-line.target{background:#f5e7b6;border-left:3px solid #a67523} @media(max-width:760px){.grid{grid-template-columns:1fr}main{padding:16px}.top{padding:30px 20px}.toolbar{position:static}.filters{width:100%}.filter{font-size:12px;padding:6px 9px}.section-title h2{font-size:20px}}@media print{.top{background:white;color:black;padding:0;border-bottom:2px solid #333}.top *{color:black}.toolbar,.print,.status,dialog{display:none!important}main{max-width:none;padding:0}.grid{display:block}.card{break-inside:avoid;margin:12px 0;box-shadow:none}.notes{background:white}.candidate-section{display:block!important}.card[hidden]{display:block!important}body{background:white;font-size:11px}.evidence{background:white}footer{margin-top:20px}}
</style></head><body><header class="top"><div class="eyebrow">MMO / 개발 기획 참고</div><h1>다음에 구현할 기능들</h1><p class="intro">기획서의 기능을 현재 프로젝트와 연결한 개발 후보입니다. 원문 근거를 확인하고, 첫 구현 범위와 선행 조건을 함께 검토할 수 있습니다.</p><div class="meta"><span><strong>${total}</strong>구현 후보</span><span><strong>${candidateGroups.length}</strong>개 분류</span><span>검토 기준 · 2026.10.26</span><span>상태 · 검토용 제안</span></div></header><main><div class="toolbar"><input id="search" type="search" placeholder="기능·기획 문서·구현 범위 검색" aria-label="구현 후보 검색"><div class="filters"><button class="filter" data-filter="all" aria-pressed="true">전체</button>${filterLabels.map((label,index)=>`<button class="filter" data-filter="${index}" aria-pressed="false">${label}</button>`).join('')}</div><button class="print" id="print">인쇄 · PDF</button></div><div class="status" id="status" aria-live="polite">${total}개 후보 표시 · 각 카드의 기획 근거를 펼쳐 문단을 확인하세요.</div>${content}<p class="empty" id="empty" hidden>검색 조건에 맞는 후보가 없습니다.</p><footer>이 목록은 구현 착수 승인이나 확정 사양이 아닙니다. 문단·표 번호는 추출본 기준입니다. 근거 원문은 HTML에 포함되어 인터넷 연결 없이 확인할 수 있습니다. <a href="IMPLEMENTATION_CANDIDATES.md">Markdown 문서</a></footer></main><dialog id="source-dialog" aria-labelledby="source-title"><div class="dialog-head"><div><strong id="source-title"></strong><span id="source-location"></span></div><button class="close" id="close-dialog">닫기</button></div><div class="source-lines" id="source-lines"></div></dialog><script>
const sources = ${data};
const cards = [...document.querySelectorAll('.card')];
let category = 'all';
function filterCards() {
  const query = document.getElementById('search').value.trim().toLocaleLowerCase('ko');
  let count = 0;
  for (const card of cards) {
    card.hidden = !((category === 'all' || card.dataset.category === category) && card.textContent.toLocaleLowerCase('ko').includes(query));
    if (!card.hidden) count++;
  }
  document.querySelectorAll('.candidate-section').forEach(section => { section.hidden = ![...section.querySelectorAll('.card')].some(card => !card.hidden); });
  document.getElementById('status').textContent = '${total}개 중 ' + count + '개 후보 표시';
  document.getElementById('empty').hidden = count > 0;
}
document.getElementById('search').addEventListener('input', filterCards);
document.querySelectorAll('.filter').forEach(button => button.addEventListener('click', () => {
  category = button.dataset.filter;
  document.querySelectorAll('.filter').forEach(item => item.setAttribute('aria-pressed', String(item === button)));
  filterCards();
}));
const dialog = document.getElementById('source-dialog');
document.querySelectorAll('.reference').forEach(button => button.addEventListener('click', () => {
  const source = sources[Number(button.dataset.source)];
  const lineNumber = Number(button.dataset.line);
  document.getElementById('source-title').textContent = source.name;
  document.getElementById('source-location').textContent = '추출본 ' + lineNumber + '줄 · 원본 페이지 번호와 다릅니다. Esc로 닫을 수 있습니다.';
  const container = document.getElementById('source-lines');
  container.replaceChildren();
  const fragment = document.createDocumentFragment();
  source.text.split(/\\r?\\n/).forEach((line,index) => {
    const span = document.createElement('span');
    span.className = 'source-line' + (index + 1 === lineNumber ? ' target' : '');
    span.dataset.line = String(index + 1);
    span.textContent = line || ' ';
    fragment.appendChild(span);
  });
  container.appendChild(fragment);
  dialog.showModal();
  requestAnimationFrame(() => {
    const target = container.querySelector('.target');
    dialog.scrollTop = target.offsetTop - 100;
  });
}));
document.getElementById('close-dialog').addEventListener('click', () => dialog.close());
dialog.addEventListener('click', event => { if (event.target === dialog && (event.clientX < dialog.getBoundingClientRect().left || event.clientX > dialog.getBoundingClientRect().right || event.clientY < dialog.getBoundingClientRect().top || event.clientY > dialog.getBoundingClientRect().bottom)) dialog.close(); });
let printState = [];
window.addEventListener('beforeprint', () => { printState = [...document.querySelectorAll('details')].map(item => [item,item.open]); printState.forEach(([item]) => { item.open = true; }); });
window.addEventListener('afterprint', () => printState.forEach(([item,open]) => { item.open = open; }));
document.getElementById('print').addEventListener('click', () => window.print());
</script></body></html>`;
const output = path.join(planning, 'IMPLEMENTATION_CANDIDATES.html');
fs.writeFileSync(output, html, 'utf8');
console.log(JSON.stringify({ output, candidates: total, references: referenceCount, embeddedSources: sources.length, bytes: Buffer.byteLength(html) }));
