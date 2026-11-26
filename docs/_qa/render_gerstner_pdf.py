from pathlib import Path
import sys
import pypdfium2 as pdfium
from pypdf import PdfReader
from PIL import Image, ImageOps, ImageDraw
sys.stdout.reconfigure(encoding='utf-8')

root=Path(__file__).resolve().parent
pdf=root/'gerstner-questions-answers-v3.pdf'
out=root/'gerstner-render-v3'
out.mkdir(exist_ok=True)
reader=PdfReader(pdf)
for i,page in enumerate(reader.pages):
    text=page.extract_text()
    print(f'page {i+1}: {len(text)} chars | {text[:95]!r}')
document=pdfium.PdfDocument(str(pdf))
thumbs=[]
for i,page in enumerate(document):
    bitmap=page.render(scale=1.6)
    image=bitmap.to_pil().convert('RGB')
    image.save(out/f'page-{i+1}.png')
    image.thumbnail((310,440))
    canvas=Image.new('RGB',(330,472),'#d9dfe6')
    canvas.paste(image,((330-image.width)//2,10))
    ImageDraw.Draw(canvas).text((12,452),f'Page {i+1}',fill='black')
    thumbs.append(canvas)
sheet=Image.new('RGB',(330*3,472*((len(thumbs)+2)//3)),'white')
for i,thumb in enumerate(thumbs): sheet.paste(thumb,((i%3)*330,(i//3)*472))
sheet.save(out/'contact.png')
from PIL import ImageChops
for i in range(len(document)):
    previous=Image.open(root/'gerstner-render-v2'/f'page-{i+1}.png').convert('RGB')
    current=Image.open(out/f'page-{i+1}.png').convert('RGB')
    print('visual change',i+1,ImageChops.difference(previous,current).getbbox())
