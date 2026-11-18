"""기획 원문을 실행하지 않고 문단·표·슬라이드·마인드맵 연결을 추출한다."""
from pathlib import Path
from zipfile import ZipFile
from xml.etree import ElementTree as ET
from html.parser import HTMLParser
import json,re,hashlib
from pypdf import PdfReader
root=Path('Docs/Planning');source=root/'Sources';out=root/'Extracted';out.mkdir(exist_ok=True)
ns={'w':'http://schemas.openxmlformats.org/wordprocessingml/2006/main','a':'http://schemas.openxmlformats.org/drawingml/2006/main'}
class BodyText(HTMLParser):
 def __init__(self):super().__init__();self.hidden=0;self.parts=[]
 def handle_starttag(self,tag,attrs):
  if tag in ['script','style']:self.hidden+=1
  if not self.hidden and tag in ['div','p','h1','h2','h3','li','tr','br','section']:self.parts.append('\n')
 def handle_endtag(self,tag):
  if tag in ['script','style']:self.hidden=max(0,self.hidden-1)
  if not self.hidden and tag in ['div','p','li','tr','section']:self.parts.append('\n')
 def handle_data(self,data):
  if not self.hidden:self.parts.append(data)
manifest=[]
for path in sorted(source.rglob('*')):
 if not path.is_file():continue
 relative=path.relative_to(source);sections=[];media=[]
 if path.suffix=='.docx':
  with ZipFile(path) as z:
   doc=ET.fromstring(z.read('word/document.xml'));body=doc.find('w:body',ns);number=0
   for item in body:
    if item.tag.endswith('}p'):
     text=''.join(n.text or '' for n in item.findall('.//w:t',ns))
     if text.strip():number+=1;sections.append(f'[문단 {number}] {text}')
    elif item.tag.endswith('}tbl'):
     number+=1;sections.append(f'[표 {number}]')
     for row in item.findall('w:tr',ns):sections.append(' | '.join(' / '.join(''.join(t.text or '' for t in p.findall('.//w:t',ns)) for p in cell.findall('w:p',ns)) for cell in row.findall('w:tc',ns)))
   for name in z.namelist():
    if name.startswith('word/media/'):
     target=root/'Embedded'/path.stem/Path(name).name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(name));media.append(str(target.relative_to(root)))
 elif path.suffix=='.pptx':
  with ZipFile(path) as z:
   slides=sorted([n for n in z.namelist() if re.fullmatch(r'ppt/slides/slide\d+\.xml',n)],key=lambda n:int(re.search(r'slide(\d+)',n).group(1)))
   for i,name in enumerate(slides,1):
    tree=ET.fromstring(z.read(name));sections.append(f'[슬라이드 {i}]\n'+'\n'.join(n.text or '' for n in tree.findall('.//a:t',ns)))
   for name in z.namelist():
    if re.fullmatch(r'ppt/notesSlides/notesSlide\d+\.xml',name):sections.append('['+name+']\n'+'\n'.join(n.text or '' for n in ET.fromstring(z.read(name)).findall('.//a:t',ns)))
    if name.startswith('ppt/media/'):
     target=root/'Embedded'/path.stem/Path(name).name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(name));media.append(str(target.relative_to(root)))
 elif path.suffix=='.pdf':
  for i,page in enumerate(PdfReader(path).pages,1):sections.append(f'[페이지 {i}]\n'+(page.extract_text() or ''))
 elif path.suffix=='.html':
  content=path.read_text(encoding='utf-8-sig');parser=BodyText();parser.feed(content);sections.append('\n'.join(line.strip() for line in ''.join(parser.parts).splitlines() if line.strip()))
  data={}
  for match in re.finditer(r'(?:let|const|var)\s+(nodes|edges|links)\s*=\s*(\[)',content):
   try:data[match.group(1)]=json.JSONDecoder().raw_decode(content[match.start(2):])[0]
   except json.JSONDecodeError:pass
  if data:
   labels={str(n['id']):n.get('label',n.get('text',str(n['id']))) for n in data.get('nodes',[])}
   sections.append('[마인드맵 노드]\n'+'\n'.join(str(n.get('label',''))+(' — '+str(n['sublabel']) if n.get('sublabel') else '') for n in data.get('nodes',[])))
   sections.append('[마인드맵 연결]\n'+'\n'.join(str(labels.get(str(e.get('from',e.get('source'))),'?'))+' → '+str(labels.get(str(e.get('to',e.get('target'))),'?'))+(' — '+str(e['label']) if e.get('label') else '') for e in data.get('edges',data.get('links',[]))))
  match=re.search(r'(?:let|const|var)\s+data\s*=\s*(\{)',content)
  if match:
   try:
    tree=json.JSONDecoder().raw_decode(content[match.start(1):])[0]
    def visit(node,depth=0):
     sections.append('  '*depth+'- '+str(node.get('label','')).replace('\n',' / '))
     for child in node.get('children',[]):visit(child,depth+1)
    sections.append('[마인드맵 계층]');visit(tree)
   except json.JSONDecodeError:pass
 text='\n\n'.join(sections);destination=out/relative.with_suffix('.txt');destination.parent.mkdir(parents=True,exist_ok=True);destination.write_text(text,encoding='utf-8')
 manifest.append({'path':str(relative),'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'characters':len(text),'blocks':len(sections),'media':media,'extracted':str(destination.relative_to(root))})
(root/'documents.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
for item in manifest:print(item['path'],item['characters'],'자',len(item['media']),'개 이미지')
