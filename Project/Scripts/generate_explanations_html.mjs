import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const source = path.join(root, 'Docs/Explanations/content.json');
const output = path.join(root, 'Docs/Explanations/explanations.html');
const data = JSON.parse(fs.readFileSync(source, 'utf8').replace(/^\uFEFF/, ''));
const escape = value => String(value).replace(/[&<>"']/g, character => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[character]));
const list = values => `<ul>${values.map(value => `<li>${escape(value)}</li>`).join('')}</ul>`;
const ids = new Set();
for (const article of data.articles) {
  if (!/^[a-z0-9-]+$/.test(article.id) || ids.has(article.id) || article.status !== '구현됨') {
    throw new Error(`설명 항목의 식별자 또는 상태가 올바르지 않습니다: ${article.id}`);
  }
  ids.add(article.id);
  for (const key of ['title','summary','goal','reviewed','example']) {
    if (!article[key]) throw new Error(`설명 누락: ${article.id}/${key}`);
  }
  for (const key of ['steps','modules','stack','cautions','debug','checks','references','history']) {
    if (!Array.isArray(article[key]) || !article[key].length) throw new Error(`설명 배열 누락: ${article.id}/${key}`);
  }
  for (const file of [...article.modules.map(module => module.file), ...article.checks, ...article.references]) {
    const resolved = path.resolve(root, file);
    if (!resolved.startsWith(root + path.sep) || !fs.existsSync(resolved)) {
      throw new Error(`설명의 근거 파일을 찾을 수 없습니다: ${file}`);
    }
  }
}
const articles = data.articles.map((article, index) => `<article id="${article.id}" data-search="${escape(JSON.stringify(article).toLowerCase())}">
  <div class="eyebrow">${String(index+1).padStart(2,'0')} · ${escape(article.status)} · 코드 확인 ${escape(article.reviewed)}</div>
  <h2>${escape(article.title)}</h2><p class="summary">${escape(article.summary)}</p>
  <h3>이 기능이 해결하는 문제</h3><p>${escape(article.goal)}</p>
  <h3>입력에서 화면까지의 처리 흐름</h3><ol class="flow">${article.steps.map(step => `<li><strong>${escape(step.title)}</strong><p>${escape(step.detail)}</p></li>`).join('')}</ol>
  <h3>어떤 모듈이 무엇을 맡는가</h3><div class="table-scroll"><table><thead><tr><th>파일</th><th>책임</th></tr></thead><tbody>${article.modules.map(module => `<tr><td><code>${escape(module.file)}</code></td><td>${escape(module.role)}</td></tr>`).join('')}</tbody></table></div>
  <h3>사용 기술과 선택 이유</h3><div class="table-scroll"><table><thead><tr><th>기술</th><th>이 기능에서의 역할</th></tr></thead><tbody>${article.stack.map(item => `<tr><td>${escape(item.name)}</td><td>${escape(item.role)}</td></tr>`).join('')}</tbody></table></div>
  <div class="example"><strong>구체적인 예로 이해하기</strong><p>${escape(article.example)}</p></div>
  <h3>수정할 때 지켜야 할 경계</h3>${list(article.cautions)}
  <h3>문제가 생기면 확인할 순서</h3><ol>${article.debug.map(item => `<li>${escape(item)}</li>`).join('')}</ol>
  <details><summary>코드 읽기와 검증 자료</summary><p>위 모듈 표를 위에서 아래로 읽고, 아래 검사와 기능 문서로 의도와 실제 동작을 대조합니다. 파일 이름은 프로젝트 루트 기준입니다.</p><h4>검증 진입점</h4>${list(article.checks)}<h4>함께 읽을 문서</h4>${list(article.references)}<h4>설명 변경 기록</h4>${list(article.history.map(item => `${item.date} · ${item.change}`))}</details>
</article>`).join('\n');
const nav = data.articles.map((article,index) => `<a href="#${article.id}" data-nav="${article.id}"><span>${String(index+1).padStart(2,'0')}</span>${escape(article.title)}</a>`).join('');
const html = `<!doctype html>
<html lang="ko"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>${escape(data.title)}</title>
<style>
:root{--ink:#182b3a;--muted:#536775;--line:#dce4e9;--paper:#fff;--bg:#f4f7f8;--accent:#087e82;--nav:#142935}*{box-sizing:border-box}html{scroll-behavior:smooth;scroll-padding-top:24px}body{margin:0;background:var(--bg);color:var(--ink);font-family:"Malgun Gothic","Noto Sans KR",system-ui,sans-serif;font-size:15px;line-height:1.85}a{color:var(--accent)}aside{position:fixed;inset:0 auto 0 0;width:286px;background:var(--nav);color:#dce8ed;padding:30px 22px;overflow:auto}aside .brand{font-weight:800;font-size:21px;color:white;line-height:1.4}aside .sub{font-size:12px;color:#9cb4c0;margin:8px 0 22px}input{width:100%;border:1px solid #46606f;background:#213c4b;color:white;border-radius:8px;padding:12px;font:inherit;font-size:14px}input::placeholder{color:#bbccd5}nav{margin-top:20px}nav a{display:flex;gap:12px;text-decoration:none;color:#d5e3eb;padding:10px 8px;border-radius:6px;font-size:13px;line-height:1.6}nav a:hover,nav a:focus{background:#2b4959;color:white}nav a span{color:#65c6c5;font-variant-numeric:tabular-nums}aside .extra{display:block;color:#99c9cb;margin:18px 8px;font-size:13px}main{max-width:1330px;margin-left:286px;padding:48px 52px 90px}header{margin-bottom:32px}h1{font-size:32px;line-height:1.4;margin:8px 0 16px;letter-spacing:-1px}h2{font-size:25px;margin:10px 0 12px;line-height:1.5}h3{font-size:17px;margin:30px 0 10px}h4{font-size:14px;margin:20px 0 6px}.tag{display:inline-block;border:1px solid #b9d9d6;background:#e8f5f1;color:#176b5c;border-radius:999px;padding:3px 12px;font-size:12px;font-weight:700}.meta{font-size:12px;color:var(--muted)}.intro{font-size:17px;max-width:850px}.notice{border-left:3px solid #7b9ca9;background:#eaf0f4;padding:14px 18px;color:#435d6d;font-size:13px;margin:22px 0}.cards{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}.cards>div{background:white;border:1px solid var(--line);border-radius:8px;padding:15px}.cards strong{display:block;font-size:16px}.cards p{font-size:12px;color:var(--muted);margin:5px 0}article,.reference{background:var(--paper);border:1px solid var(--line);border-radius:12px;padding:34px;margin:28px 0;box-shadow:0 3px 18px #102a3c04}.eyebrow{font-size:12px;color:var(--accent);font-weight:700;letter-spacing:.3px}.summary{font-size:17px;color:#3d5868;border-bottom:1px solid var(--line);padding-bottom:22px}.flow{list-style:none;counter-reset:steps;padding:0;display:grid;gap:12px}.flow li{counter-increment:steps;border:1px solid var(--line);border-left:3px solid #40a8a4;background:#f7fafb;border-radius:6px;padding:12px 16px 12px 50px;position:relative}.flow li:before{content:counter(steps);position:absolute;left:17px;top:12px;color:var(--accent);font-weight:800}.flow p{margin:4px 0;font-size:14px}p{margin:10px 0}li{padding-left:3px;margin:7px 0}table{width:100%;border-collapse:collapse;font-size:13px}th,td{text-align:left;vertical-align:top;padding:12px 14px;border:1px solid var(--line)}th{background:#edf4f5;color:#244c5a}td:first-child{width:45%}code{font:12px/1.7 Consolas,monospace;overflow-wrap:anywhere;color:#23515b}td code{display:block}.table-scroll{overflow:auto}.example{background:#edf7f3;border:1px solid #cce3d6;border-radius:8px;padding:18px 20px;margin:26px 0}.example p{font-size:14px}details{border-top:1px solid var(--line);margin-top:28px;padding-top:16px}summary{cursor:pointer;color:var(--accent);font-weight:700}.reference h2{font-size:23px}.glossary{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}.glossary>div{padding:13px;background:#f4f7f8;border-radius:7px}.glossary strong{font-size:14px}.glossary p{font-size:13px;color:var(--muted);margin:4px 0}footer{font-size:12px;color:var(--muted)}#empty{display:none;padding:40px;background:white;border:1px solid var(--line);border-radius:8px}.hidden{display:none!important}.count{font-size:12px;color:#b4ccd5;margin-top:12px}
@media(max-width:980px){aside{position:static;width:auto;padding:22px}aside .sub{margin-bottom:12px}nav{display:flex;flex-wrap:wrap;gap:5px}nav a{padding:7px;font-size:12px;flex:1 1 200px}aside .extra{display:inline-block;margin:12px 12px 0 0}main{margin:0;padding:24px 16px 50px}h1{font-size:27px}article,.reference{padding:22px}.cards{grid-template-columns:1fr}.glossary{grid-template-columns:1fr}}
@media print{aside{display:none}main{margin:0;padding:0;max-width:none}body{background:white;font-size:11pt}article,.reference{break-inside:auto;box-shadow:none;border:0;padding:12px 0}details{display:block}.cards{display:none}h2,h3{break-after:avoid}.hidden{display:block!important}}
</style></head><body>
<aside><div class="brand">MMO<br>구현 원리와 기술 설명</div><p class="sub">주니어 개발자를 위한 코드 읽기 안내</p><label for="search" class="sub">기능·기술·파일명 검색</label><input id="search" type="search" placeholder="예: 색상, 입력, Stencil" autocomplete="off"><div id="count" class="count">완료 기능 ${data.articles.length}개 설명</div><nav aria-label="기능 목차">${nav}</nav><a class="extra" href="#glossary">기초 용어 사전</a><a class="extra" href="#coverage">설명 범위와 후속 문서화</a></aside>
<main><header><span class="tag">코드·기능 문서 확인 기반</span><h1>${escape(data.title)}</h1><p class="intro">${escape(data.intro)}</p><p class="meta">마지막 정리 ${escape(data.updated)} · 오프라인 단일 HTML · 외부 라이브러리 없음</p><div class="notice">${escape(data.scope)}</div><div class="cards"><div><strong>README.md</strong><p>무엇이 추가·수정됐는지와 사용자가 알아야 할 제한</p></div><div><strong>IMPLEMENTATION_PROMPTS.md</strong><p>어떤 구현 요청과 요구사항이 있었는지</p></div><div><strong>explanations.html</strong><p>왜 이 구조로 만들었으며 코드가 어떻게 연결되는지</p></div></div></header>
<div id="empty" role="status">검색 결과가 없습니다. 다른 기능 이름이나 파일명을 입력해 주세요.</div>${articles}
<section class="reference" id="glossary"><h2>처음 등장한 기술 용어</h2><p>용어 이름을 외우기보다 이 프로젝트에서 맡은 역할과 함께 읽습니다.</p><div class="glossary">${data.glossary.map(([name,meaning])=>`<div><strong>${escape(name)}</strong><p>${escape(meaning)}</p></div>`).join('')}</div></section>
<section class="reference" id="coverage"><h2>설명 범위와 후속 문서화</h2><h3>이미 구현됐지만 상세 설명을 더 보완할 영역</h3>${list(data.pendingDocumentation)}<h3>완료한 기능과 구분하는 개발 후보</h3>${list(data.notImplemented)}<h3>앞으로 각 기능에 추가할 내용</h3><p>사용 목적, 입력과 데이터 흐름, 모듈 책임, 기술 선택 이유, 구체적인 예, 변경 시 주의점, 문제 확인 순서, 코드·검증 진입점을 같은 형식으로 누적합니다. 계획을 구현 사실로 기록하지 않고 기능이 변경되면 현재 설명과 변경 기록을 함께 갱신합니다.</p></section>
<footer>이 문서는 소스 코드를 자동 해석해 생성한 설명이 아닙니다. 확인한 내용을 Docs/Explanations/content.json에 작성하고 생성 스크립트가 HTML을 만듭니다. 이후 코드 변경 시 설명도 함께 검토해야 합니다.</footer></main>
<script>
const field=document.querySelector('#search');const articles=[...document.querySelectorAll('article[data-search]')];const nav=[...document.querySelectorAll('[data-nav]')];
field.addEventListener('input',()=>{const words=field.value.trim().toLocaleLowerCase().split(/\\s+/).filter(Boolean);let visible=0;for(const article of articles){const matched=words.every(word=>article.dataset.search.includes(word));article.classList.toggle('hidden',!matched);nav.find(item=>item.dataset.nav===article.id)?.classList.toggle('hidden',!matched);if(matched)visible++;}document.querySelector('#count').textContent=visible+' / '+articles.length+'개 기능';document.querySelector('#empty').style.display=visible?'none':'block';});
</script></body></html>`;
fs.writeFileSync(output, html, 'utf8');
console.log(`설명 HTML 생성 완료: ${data.articles.length}개 기능, ${output}`);
