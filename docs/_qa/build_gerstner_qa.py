from pathlib import Path
from copy import deepcopy
from math import pi, sqrt
from docx import Document
from docx.shared import Mm, Pt, RGBColor
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'docs' / 'gerstner-questions-answers.docx'
doc = Document()
section = doc.sections[0]
section.page_width, section.page_height = Mm(210), Mm(297)
section.top_margin, section.bottom_margin = Mm(17), Mm(17)
section.left_margin, section.right_margin = Mm(19), Mm(19)
section.header_distance, section.footer_distance = Mm(8), Mm(8)

def font(style, name='맑은 고딕', size=10.5):
    style.font.name = name
    style.font.size = Pt(size)
    style.font.color.rgb = RGBColor(0,0,0)
    style.element.get_or_add_rPr().get_or_add_rFonts().set(qn('w:eastAsia'),'맑은 고딕')

font(doc.styles['Normal'])
doc.styles['Subtitle'].font.italic = False
doc.styles['Normal'].paragraph_format.line_spacing = 1.13
doc.styles['Normal'].paragraph_format.space_after = Pt(5)
for name,size in [('Title',23),('Subtitle',11),('Heading 1',16),('Heading 2',11.5),('Caption',9)]:
    font(doc.styles[name],size=size)
    doc.styles[name].paragraph_format.space_after = Pt(6)
    doc.styles[name].paragraph_format.space_before = Pt(7)
    doc.styles[name].paragraph_format.keep_with_next = True
font(doc.styles['Header'],size=8)
font(doc.styles['Footer'],size=8)
header = section.header.paragraphs[0]
header.text = 'GERSTNER OCEAN STUDY     |     코드 기반 질문과 답변'
footer = section.footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.RIGHT
footer.add_run('2026 11 17     •     ')
field = OxmlElement('w:fldSimple'); field.set(qn('w:instr'),'PAGE'); footer._p.append(field)
doc.core_properties.title = 'Gerstner 파도 렌더링 질문과 답변'
doc.core_properties.author = 'Codex'
doc.core_properties.subject = '현재 Direct3D 11 코드의 파도 운동 노멀 계산 조명 색 공간 설명'

def p(text='', bold=False):
    paragraph = doc.add_paragraph()
    paragraph.add_run(text).bold = bold
    return paragraph

def h(text): doc.add_heading(text,level=2)
def page(title):
    paragraph=doc.add_heading(title,level=1)
    paragraph.paragraph_format.page_break_before=True

def code(text):
    paragraph = doc.add_paragraph()
    paragraph.paragraph_format.space_before = Pt(3)
    paragraph.paragraph_format.space_after = Pt(6)
    shade=OxmlElement('w:shd'); shade.set(qn('w:fill'),'F1F4F6'); paragraph._p.get_or_add_pPr().append(shade)
    run=paragraph.add_run(text); run.font.name='Consolas'; run.font.size=Pt(9)
    run._element.get_or_add_rPr().get_or_add_rFonts().set(qn('w:eastAsia'),'맑은 고딕')
    return paragraph

def table(headers, rows, widths):
    t=doc.add_table(rows=1,cols=len(headers)); t.alignment=WD_TABLE_ALIGNMENT.CENTER; t.autofit=False
    borders=OxmlElement('w:tblBorders')
    for side in ['top','left','bottom','right','insideH','insideV']:
        edge=OxmlElement('w:'+side); edge.set(qn('w:val'),'single'); edge.set(qn('w:sz'),'4'); edge.set(qn('w:color'),'D9D9D9'); borders.append(edge)
    t._tbl.tblPr.append(borders)
    for i,width in enumerate(widths): t.columns[i].width=Mm(width)
    for row_index, values in enumerate([headers]+rows):
        cells=t.rows[0].cells if row_index==0 else t.add_row().cells
        for i,text in enumerate(values):
            cells[i].width=Mm(widths[i]); cells[i].vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER
            props=cells[i]._tc.get_or_add_tcPr()
            margins=OxmlElement('w:tcMar')
            for side in ['top','bottom','left','right']:
                el=OxmlElement('w:'+side); el.set(qn('w:w'),'75'); el.set(qn('w:type'),'dxa'); margins.append(el)
            props.append(margins)
            shade=OxmlElement('w:shd'); shade.set(qn('w:fill'),'E4ECF2' if row_index==0 else 'FFFFFF'); props.append(shade)
            paragraph=cells[i].paragraphs[0]; paragraph.paragraph_format.space_after=Pt(1); paragraph.paragraph_format.line_spacing=1.05
            run=paragraph.add_run(str(text)); run.font.size=Pt(9); run.bold=(row_index==0)
        no_split=OxmlElement('w:cantSplit'); t.rows[row_index]._tr.get_or_add_trPr().append(no_split)
    repeat=OxmlElement('w:tblHeader'); t.rows[0]._tr.get_or_add_trPr().append(repeat)
    gap=doc.add_paragraph()
    gap.paragraph_format.space_after=Pt(0)
    gap.paragraph_format.line_spacing=Pt(4)
    return t

def mr(text):
    el=OxmlElement('m:r'); te=OxmlElement('m:t'); te.set(qn('xml:space'),'preserve'); te.text=str(text); el.append(te); return el
def sub(base,index):
    el=OxmlElement('m:sSub'); a=OxmlElement('m:e'); a.append(mr(base)); b=OxmlElement('m:sub'); b.append(mr(index)); el.extend([a,b]); return el
def power(base,exponent):
    el=OxmlElement('m:sSup'); a=OxmlElement('m:e'); a.append(mr(base) if isinstance(base,str) else base); b=OxmlElement('m:sup'); b.append(mr(exponent)); el.extend([a,b]); return el
def frac(top,bottom):
    el=OxmlElement('m:f'); a=OxmlElement('m:num'); a.append(mr(top)); b=OxmlElement('m:den'); b.append(mr(bottom)); el.extend([a,b]); return el
def radical(part):
    el=OxmlElement('m:rad'); prop=OxmlElement('m:radPr'); hide=OxmlElement('m:degHide'); hide.set(qn('m:val'),'1'); prop.append(hide)
    deg=OxmlElement('m:deg'); body=OxmlElement('m:e'); body.append(mr(part) if isinstance(part,str) else part)
    el.extend([prop,deg,body]); return el
def eq(*parts):
    paragraph=doc.add_paragraph(); paragraph.paragraph_format.space_after=Pt(4)
    math=OxmlElement('m:oMath')
    for part in parts: math.append(mr(part) if isinstance(part,str) else part)
    paragraph._p.append(math)
    return paragraph

def link(label,url,same_line=False):
    paragraph=doc.paragraphs[-1] if same_line else doc.add_paragraph()
    if same_line: paragraph.add_run('    |    ')
    paragraph.paragraph_format.space_after=Pt(3)
    hyperlink=OxmlElement('w:hyperlink')
    rel=paragraph.part.relate_to(url,'http://schemas.openxmlformats.org/officeDocument/2006/relationships/hyperlink',is_external=True)
    hyperlink.set(qn('r:id'),rel)
    run=OxmlElement('w:r'); prop=OxmlElement('w:rPr'); color=OxmlElement('w:color'); color.set(qn('w:val'),'245478'); prop.append(color); size=OxmlElement('w:sz'); size.set(qn('w:val'),'17'); prop.append(size); run.append(prop)
    text=OxmlElement('w:t'); text.text=label; run.append(text); hyperlink.append(run); paragraph._p.append(hyperlink)

doc.add_paragraph('Gerstner 파도 렌더링 질문과 답변','Title')
doc.add_paragraph('현재 코드의 운동 수식부터 노멀과 색상 출력까지','Subtitle')
p('질문을 9개 주제로 묶었습니다. 현재 simulator 소스를 기준으로 설명하며, 새 기능을 구현하거나 기존 코드를 변경한 문서는 아닙니다. 수식과 본문은 Word에서 수정할 수 있습니다.')
p('핵심은 정점의 왕복 운동과 파도 패턴의 진행을 구분하는 것입니다. 노멀은 전체 표면 위치를 미분해 VS에서 구하고, PS에서는 보간된 노멀로 조명과 반사를 계산합니다.')
doc.add_heading('1 HLSL 문법과 상수 버퍼 생성 속성',level=1)
h('sincos와 두 가지 속성은 무엇인가')
table(['표현','현재 코드에서 하는 일'],[
('sincos(phase, s, c)','s=sin(phase), c=cos(phase)를 출력 인자로 기록합니다. 입력은 라디안이며 반환값은 없습니다. 두 결과를 위치와 미분에 재사용합니다. 항상 단일 명령 또는 더 빠른 코드가 된다는 보장은 없습니다.'),
('[loop]','함수가 아닌 컴파일 속성입니다. for문을 반복 제어 흐름으로 생성하도록 지정합니다. 파도마다 별도 스레드를 만든다는 뜻은 아닙니다.'),
('[numthreads(4,1,1)]','Compute Shader의 그룹 하나에 논리 스레드 4개를 배치합니다. 검증용 CS에서 Dispatch(1,1,1)로 한 그룹을 실행해 네 위치를 계산합니다. 물을 그리는 VS/PS에는 적용되지 않습니다.')],[44,128])
h('상수 버퍼는 언제 바뀌는가')
p('constant는 셰이더가 그리기 중 공통으로 읽는 데이터라는 뜻입니다. 생성 이후 영원히 바뀌지 않는다는 뜻은 아닙니다. CPU가 매 프레임 시간과 카메라를 갱신합니다.')
table(['생성 또는 연결 값','의미'],[
('ByteWidth = 384','FrameConstants 전체 바이트 수. 16의 배수로 맞춥니다.'),
('Usage = DYNAMIC','CPU가 자주 새 내용을 쓰는 리소스입니다.'),
('BindFlags = CONSTANT_BUFFER','일반 정점 데이터가 아닌 셰이더 상수로 연결합니다.'),
('CPUAccessFlags = WRITE','CPU 쓰기를 허용합니다.'),
('Map WRITE_DISCARD','이전 내용 보존 없이 새 프레임 전체를 기록합니다.'),
('VS/PS의 b0','같은 버퍼를 두 단계의 slot 0에 각각 연결합니다.')],[65,107])

page('2 상수 버퍼에 들어가는 실제 값')
p('관련 코드: ocean/OceanSettings.h, shaders/Frame.hlsli, App::DrawFrame. CPU 구조와 HLSL cbuffer는 같은 순서와 크기를 사용합니다.')
table(['필드와 offset','역할과 현재 값'],[
('viewProjection\n0바이트','64바이트 행렬. world 위치를 clip 공간으로 바꿉니다. row_major와 mul(position, matrix)를 사용합니다.'),
('cameraPositionAndTime\n64바이트','xyz=월드 카메라 위치, w=파도 시간(초). 시간 정지는 이 w의 증가를 멈춥니다.'),
('sunDirectionAndExposure\n80바이트','xyz=표면에서 태양으로 향하는 방향 (-0.45,0.72,0.38). PS에서 정규화합니다. w=노출 배율, 기본 1.'),
('waterColorAndRoughness\n96바이트','rgb=linear 물색 (0.008,0.12,0.17), w=거칠기 0.23. 거칠기는 현재 단순 하이라이트의 폭을 조절합니다.'),
('waveControls\n112바이트','x=파도 수(0/1/5), y=표시 모드(0 단순 조명, 1 높이, 2 노멀, 3 물 조명), z=잔물결 여부, w=미사용.'),
('waves[8]\n128바이트','파도당 32바이트, 최대 8개. 현재 다중 파도는 5개를 사용합니다.')],[64,108])
h('파도 하나의 32바이트 구성')
table(['성분','의미'],[
('directionAmplitudeLength.xy','정규화된 XZ 방향 d=(dx,dz). xy의 y 성분은 월드 Z에 대응합니다.'),
('directionAmplitudeLength.z','진폭 A. 기준 높이에서 꼭대기까지의 거리입니다.'),
('directionAmplitudeLength.w','파장 L. 인접한 두 마루 사이 거리입니다.'),
('steepnessPhasePadding.x','수평 변위 계수 q. 수평 궤도 반지름은 qA입니다.'),
('steepnessPhasePadding.y','초기 위상 φ. 같은 파도 모양의 시작 위치를 바꿉니다.'),
('steepnessPhasePadding.zw','현재 미사용. 초기값 0입니다.')],[81,91])
p('주의: 벡터의 .w는 네 번째 성분이라는 이름이고, 수식의 ω는 각주파수입니다. directionAmplitudeLength.w에는 ω가 아니라 파장 L이 들어 있습니다.',True)
p('모든 정점이 같은 설정을 읽되, 자신의 기준 위치가 다르므로 서로 다른 위상과 높이를 계산합니다. 상수 버퍼가 정점별 노멀을 보관하는 것은 아닙니다.')
link('Microsoft HLSL sincos','https://learn.microsoft.com/en-us/windows/win32/direct3dhlsl/dx-graphics-hlsl-sincos')
link('Microsoft for 속성','https://learn.microsoft.com/en-us/windows/win32/direct3dhlsl/dx-graphics-hlsl-for',True)
link('Microsoft numthreads','https://learn.microsoft.com/en-us/windows/win32/direct3dhlsl/sm5-attributes-numthreads',True)

page('3 정점의 왕복 운동과 파도의 진행')
h('왜 정점은 왔다 갔다 하고 한 방향으로 흐르지 않는가')
p('현재 수면은 기준점마다 sin/cos 변위를 더하는 방식입니다. 시간에 따라 누적되는 해류나 속도 적분을 구현하지 않았습니다. 따라서 기준 정점은 제자리 주변에서 궤도 운동하고, 마루의 위치를 나타내는 패턴은 앞으로 진행합니다.')
eq('P.x = x + q A ',sub('d','x'),' cos θ')
eq('P.y = A sin θ')
eq('P.z = z + q A ',sub('d','z'),' cos θ')
p('위상 θ가 시간에 따라 바뀌므로 수평 변위와 높이는 1/4주기 어긋나게 왕복합니다. 방향 d를 따라 잰 수평 변위를 Δs라고 하면 Δs=qA cosθ, Δy=A sinθ입니다. 둘을 함께 보면 타원 궤도입니다. q=1이면 이 매개변수 궤도는 원입니다.')
table(['시간','위상 예시','수평 Δs','높이 Δy'],[
('0','0','+qA','0'),('T/4','−π/2','0','−A'),('T/2','−π','−qA','0'),('3T/4','−3π/2','0','+A'),('T','−2π','+qA','0')],[27,43,51,51])
p('표는 초기 위상이 0인 기준 정점의 한 주기입니다. 한 주기 후 시작점으로 돌아옵니다. 합성 파도도 각 변위는 유계이며, 계속 누적되는 한 방향 흐름을 만들지 않습니다. 정점 표본의 운동과 엄밀한 유체 입자의 운동을 완전히 동일시하지는 않습니다.')
h('현재는 X와 Y 방향으로만 움직이는가')
p('아닙니다. 수평면은 XZ이고 높이는 Y입니다. d=(1,0)인 파도만 X/Y로 움직입니다. d=(0,1)이면 Z/Y, 두 성분이 있으면 X/Y/Z가 모두 바뀝니다. 다만 단일 파도 하나의 궤도는 d와 Y가 만드는 평면 안에 놓입니다.')
p('첫 파도의 입력 방향 (1,0.3)을 정규화하면 약 (0.958,0.287)입니다. A=1.25m, q=0.8이므로 수평 반지름 qA=1m이며, X 변위 최대 약 0.958m, Z 변위 최대 약 0.287m, Y 변위 최대 1.25m입니다.')
h('방향 d가 필요한 이유')
p('d는 파도가 어느 쪽으로 진행할지와 어느 방향으로 수평 이동할지를 지정합니다. dot(d,baseXZ)는 기준점을 그 진행 방향의 1차원 거리로 바꿉니다. d를 길이 1로 맞춰야 방향 크기가 파장과 진폭까지 뜻하지 않게 바꾸지 않습니다.')

page('4 파수 각주파수 위상이 만들어지는 과정')
p('관련 코드: WaveMath.hlsli의 k, omega, phase. 여기서 시간은 초, 좌표와 파장은 미터입니다. θ는 코드의 phase이며 단위는 라디안입니다.')
h('k는 공간에서 얼마나 빨리 반복되는가')
p('sin/cos는 각도가 2π만큼 변하면 한 번 반복됩니다. 파장 L미터를 이동했을 때 2π가 변해야 하므로 kL=2π, 따라서 k=2π/L입니다.')
eq('k = ',frac('2π','L'),'    [rad/m]')
h('ω는 시간에 따라 얼마나 빨리 반복되는가')
p('ω는 각주파수입니다. 1초에 위상이 얼마나 변하는지 나타냅니다. 현재 코드는 중력이 지배하는 깊은 물 파도의 근사 관계 ω²=gk를 사용하고, 양의 제곱근을 택합니다. 이는 임의의 속도 공식이 아니라 선택한 파도 모델의 가정입니다. 얕은 물이나 표면장력이 중요한 작은 물결에는 다른 관계가 필요합니다.')
eq(power('ω','2'),' = g k,     ω = ',radical('g k'),',     g = 9.81 m/s²')
eq('T = ',frac('2π','ω'),'    [s],       f = ',frac('1','T'),'    [Hz]')
h('θ는 지금 파도의 어느 부분인가')
eq('θ = k (',sub('d','x'),' x + ',sub('d','z'),' z) − ω t + φ')
p('공간항은 위치마다 다른 높이를 만들고, 시간항은 그 높이 패턴을 움직입니다. φ는 시작 오프셋입니다. 방향에 수직으로 이동하면 dot 값이 같아 같은 위상의 마루 선을 따라가게 됩니다.')
h('정점은 돌아오는데 마루는 왜 앞으로 가는가')
p('마루를 따라가면 위상은 π/2 같은 일정한 값입니다. d 방향 거리 s에 대해 ks−ωt+φ를 일정하게 유지하려면, 시간이 늘 때 s도 늘어야 합니다. 그래서 마루의 진행 속도는 ω/k이며 방향은 +d입니다.')
eq('c = ',frac('ω','k'),' = ',radical(frac('g L','2π')),'    [m/s]')
p('첫 파도 L=38m에서는 k≈0.16535rad/m, ω≈1.2736rad/s, 주기 T≈4.93초, 마루 속도 c≈7.70m/s입니다. 이 속도는 마루 패턴의 속도이며, 정점이 매초 7.70m씩 누적 이동한다는 뜻이 아닙니다.')
link('파도 모델과 접선의 배경 NVIDIA GPU Gems 1장','https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models')

page('5 θ의 미분과 Tx 성분의 유도')
p('목표는 기준 좌표 x를 조금 움직였을 때 최종 위치 P의 각 성분이 얼마나 변하는지 알아내는 것입니다. t와 z, 파도 설정은 고정하고 x만 바꾸므로 편미분이라고 합니다.')
h('θ의 미분은 어떻게 구하는가')
eq('θ = k (',sub('d','x'),' x + ',sub('d','z'),' z) − ω t + φ')
p('x가 Δx만큼 변하면 θ의 변화량은 k·dx·Δx입니다. 이를 Δx로 나누면 k·dx입니다. 나머지 항은 x와 무관하므로 미분값이 0입니다.')
eq(frac('∂θ','∂x'),' = k ',sub('d','x'),',       ',frac('∂θ','∂z'),' = k ',sub('d','z'),',       ',frac('∂θ','∂t'),' = −ω')
h('sinθ를 미분할 때 왜 θ의 미분도 곱하는가')
p('sin은 θ를 입력으로 받고, θ는 다시 x를 입력으로 받습니다. x의 변화가 θ를 얼마나 바꾸는지와, 그 θ 변화가 sinθ를 얼마나 바꾸는지를 곱합니다. 이것이 연쇄법칙입니다.')
eq(frac('∂ sin θ','∂x'),' = cos θ × ',frac('∂θ','∂x'),' = cos θ × k ',sub('d','x'))
h('Tx.x는 최종 X 위치를 기준 x로 미분한 값')
eq('P.x = x + q A ',sub('d','x'),' cos θ')
eq('Tx.x = 1 + q A ',sub('d','x'),' × (−sin θ) × (k ',sub('d','x'),')')
eq('Tx.x = 1 − q A k ',power(sub('d','x'),'2'),' sin θ')
p('앞의 1은 원래 좌표 x의 미분입니다. dx가 두 번 곱해지는 이유는 수평 변위의 방향 성분에 한 번, θ가 x에 따라 변하는 비율에 한 번 들어가기 때문입니다.')
h('Tx.y는 최종 높이를 기준 x로 미분한 값')
eq('P.y = A sin θ')
eq('Tx.y = A cos θ × (k ',sub('d','x'),') = A k ',sub('d','x'),' cos θ')
p('높이 수식에는 원래 x 항이나 수평 변위 계수 q가 없으므로, Tx.y에는 기준항 1도 q도 없습니다. 나머지 Tx.z는 −qAk·dx·dz·sinθ입니다. Tz는 같은 방법으로 z에 대해 미분합니다.')
p('숫자 예시: d=(1,0), A=1, q=0.5, L=2π이면 k=1입니다. θ=0에서 Tx=(1,1,0)으로 표면이 올라가며, θ=π/2에서 Tx=(0.5,0,0)으로 마루의 높이 기울기는 0이고 수평 간격은 압축됩니다.')

page('6 기준 접선과 노멀을 계산하는 GPU 단계')
h('변위만 미분해도 노멀을 구할 수 있지 않은가')
p('노멀은 변위 방향이 아니라 최종 표면의 방향에 수직이어야 합니다. 최종 위치는 P=(x,0,z)+변위이므로, 기준 평면도 미분에 포함해야 합니다.')
eq('Tx = (1,0,0) + Σ ',frac('∂변위','∂x'))
eq('Tz = (0,0,1) + Σ ',frac('∂변위','∂z'))
eq('N = normalize(cross(Tz, Tx))')
p('진폭이 모두 0이면 변위 미분은 0입니다. 기준항이 있어야 Tx=(1,0,0), Tz=(0,0,1), N=(0,1,0)이 됩니다. 기준항을 지우면 cross(0,0)이 되어 유효한 노멀을 만들 수 없습니다. 단일 파도에서는 두 변위 미분이 서로 나란해지는 문제도 생깁니다.')
p('접선은 변형된 위치 자체를 향하는 벡터도 아닙니다. 기준 좌표에서 한 방향으로 조금 이동할 때 표면이 이어지는 방향입니다. 기준항은 파도마다 더하지 않고 전체 합성에서 한 번씩만 더합니다.')
h('언제 무엇을 받아 노멀을 계산하는가')
code('CPU: 기준 정점 VB + 시간/방향/진폭/파장 CB\n  ↓ IA: POSITION float3를 읽음\nVS: EvaluateWaves(position.xz, time)\n  → 위치와 Tx/Tz 계산 → cross → worldNormal\n  ↓ Rasterizer: 삼각형 안에서 노멀/위치를 보간\nPS: normalize(worldNormal) → 선택적 잔물결 → 조명\n  ↓ OM: 깊이 검사 후 RTV에 색 기록')
p('VS에서 필요한 입력은 기준 위치의 XZ, CB의 시간, 파도 수와 각 파도의 방향·진폭·파장·q·위상입니다. 다른 정점의 위치는 읽지 않습니다. 표면 수식 자체에서 방향을 알 수 있기 때문입니다. 검증용 CS도 같은 함수를 호출하지만 일반 화면의 노멀 계산을 대신하지 않습니다.')
h('왜 GS에서 하지 않는가')
p('GS는 삼각형 세 정점 등 primitive 단위 입력을 받습니다. 여기서 두 변의 외적으로 구하면 삼각형 평면의 노멀을 얻어 각진 면 표현이 됩니다. 현재 필요한 것은 매끈한 연속 파도 수식의 노멀이므로 VS에서 직접 구합니다. GS에서도 해석적 계산은 가능하지만 추가 단계와 중복 계산이 필요하고, 면 사이 평균화도 자동으로 해결되지 않습니다. 현재 GS는 nullptr입니다.')
link('Microsoft Geometry Shader의 primitive 단위 입력','https://learn.microsoft.com/en-us/windows/win32/direct3d11/geometry-shader-stage')

page('7 PS에서 조명해도 격자와 각짐이 보이는 이유')
p('정점 기반 물이라고 격자가 반드시 선명해야 하는 것은 아닙니다. 다만 PS에서 조명을 계산한다고 해서 삼각형 형상과 입력 노멀이 자동으로 연속 곡면이 되지는 않습니다. 아래는 현재 코드에서 확인할 수 있는 원인 후보이며, 사용자가 본 특정 장면의 주원인은 표시 모드를 비교해야 확정할 수 있습니다.')
table(['관찰되는 형태','가능한 원인'],[
('파도 외곽선이 각짐','VS는 정점만 움직입니다. 정점 사이의 실제 기하는 평평한 삼각형이므로 실루엣은 격자 해상도에 제한됩니다.'),
('삼각형 방향의 밝기 변화','해석적 노멀도 현재는 정점에서만 계산합니다. 내부 픽셀에는 보간한 값이 들어가므로 정확한 픽셀별 해석적 노멀과 다릅니다. 정규화가 그 오차를 모두 없애지는 않습니다.'),
('밝은 반점이 잘리거나 깜빡임','현재 하이라이트는 거칠기 0.23에서 약 375승인 매우 좁은 함수입니다. 작은 노멀 오차가 큰 밝기 차이가 됩니다. 잔물결과 픽셀 샘플링의 aliasing도 원인 후보입니다.'),
('삼각형 선이 직접 보임','W 키의 wireframe 상태부터 확인합니다. 현재 sample count는 1이며 MSAA/TAA를 적용하지 않았습니다.')],[53,119])
h('구분해서 확인할 순서')
p('① W를 끄고 Space로 정지합니다. ② N으로 기하 노멀 자체가 각져 보이는지 봅니다. ③ 4단계에서 R을 꺼 잔물결 영향을 분리합니다. ④ G로 단일 파도와 합성을 비교합니다. ⑤ roughness를 올려 좁은 하이라이트의 영향을 비교합니다.')
h('후속 개선은 무엇을 바꾸는가')
p('격자/LOD 세분화는 형상과 실루엣을 개선합니다. 보간한 기준 XZ로 PS에서 파도 접선을 재평가하면 연속 수식에 가까운 픽셀 노멀을 얻을 수 있지만 파도 계산 비용이 픽셀 수만큼 늘어납니다. 또한 이미 삼각형으로 근사한 실루엣 자체는 고치지 못합니다.')
p('법선맵, 잔물결 필터링, specular anti-aliasing은 재질 디테일의 깜빡임을 줄이는 방향입니다. MSAA는 주로 기하 경계의 샘플을 늘리므로 표면 내부의 모든 하이라이트 aliasing을 해결하지 않습니다. TAA는 시간 누적에 따른 별도 장단점이 있습니다.')
p('따라서 각짐이 보이면 먼저 형상·노멀 보간·재질·샘플링 중 어느 단계인지 분리해야 합니다. 이번 문서는 원리를 설명하며 이 개선들을 적용한 변경 사항은 아닙니다.',True)

page('8 현재 물의 색은 어떻게 정해지는가')
p('관련 코드: OceanSettings.h, App::DrawFrame, WaterLighting.hlsli, OceanPS.hlsl. 현재는 물 깊이에 따른 흡수나 배경 굴절을 계산하지 않는 단순 표면 재질입니다.')
h('기본 물색과 표면을 비추는 빛')
code('waterColor = float3(0.008, 0.12, 0.17); // linear RGB\nbody = waterColor * (0.5 + 0.5 * saturate(dot(N, L)));')
p('기본색은 파랑/초록 비중이 큰 어두운 청록색입니다. N은 표면 노멀, L은 표면→태양 방향입니다. dot(N,L)이 클수록 태양을 향한 표면이 밝아집니다. 이 body 항은 학습용 근사이며 물의 완전한 물리 산란 모델은 아닙니다.')
h('카메라 각도에 따른 하늘 반사')
code('V = normalize(cameraPosition - worldPosition);\nF = 0.02 + 0.98 * pow(1 - saturate(dot(N,V)), 5);\nreflectedSky = SkyReflection(reflect(-V, N));')
p('F는 Fresnel의 Schlick 근사입니다. 정면에서는 낮은 반사 비율, 표면을 비스듬히 볼수록 높은 비율이 됩니다. SkyReflection은 반사 방향의 높이에 따라 하늘색을 보간합니다. 실제 배나 섬의 반사 텍스처를 읽는 것은 아닙니다.')
h('태양 하이라이트와 최종 합성')
code('H = normalize(L + V);\nexponent = lerp(480, 24, roughness);\nhighlight = pow(saturate(dot(N,H)), exponent)\n          * saturate(dot(N,L));\ncolor = lerp(body, reflectedSky, F)\n      + float3(1,0.88,0.65) * highlight * 0.9;')
p('roughness가 작으면 지수가 커져 반점이 좁고 날카로워집니다. 이 값은 단순한 하이라이트 폭 조절이며 GGX 같은 완전한 microfacet BRDF는 아닙니다. 노멀을 바꾸면 기본색을 그대로 두어도 반사 방향과 하이라이트가 달라져 물색이 달라 보입니다.')
p('그 뒤 노출 배율을 곱하고, 격자 가장자리를 배경색 (0.52,0.66,0.73)에 섞습니다. 마지막에 표시용 sRGB로 변환합니다. alpha는 1이고 블렌딩은 꺼져 있습니다. 높이 모드는 청색↔황색, 노멀 모드는 N×0.5+0.5의 진단용 색을 별도로 출력합니다.')

page('9 RTV와 linear RGB 및 sRGB의 관계')
h('RGB라는 이름만으로는 값의 의미가 정해지지 않는다')
p('RGB는 빨강·초록·파랑 세 채널이라는 뜻입니다. 그 값이 빛의 양에 비례하는 linear 값인지, 화면과 저장을 위한 비선형 sRGB 값인지는 별도 약속입니다. 현재 waterColor와 조명 중간 결과는 linear로 취급합니다.')
p('linear 0.5는 기준 흰색 대비 빛의 양이 절반이라는 뜻입니다. sRGB 코드값 0.5는 같은 빛의 양이 아니며, 디코딩하면 linear 약 0.214입니다. 조명 더하기와 색 혼합은 linear에서 수행해야 빛의 양에 맞습니다.')
h('RTV 형식이 변환 여부를 결정한다')
p('RTV는 Render Target View로, 출력 텍스처를 어떤 형식으로 기록할지 지정하는 view입니다. 픽셀 데이터 자체를 뜻하는 이름은 아닙니다. 현재 back buffer와 RTV는 R8G8B8A8_UNORM이며 RGB/A 각각 8비트입니다.')
p('UNORM은 [0,1]을 0~255 정수로 양자화하는 형식입니다. 이 형식 자체가 내용이 linear인지 sRGB인지 선언하지는 않습니다. 또한 sRGB 인코딩을 자동 수행하지 않습니다. 현재는 일반 SDR 화면에 표시할 값을 PS에서 미리 인코딩해서 이 RTV에 씁니다.')
table(['경로','올바른 출력 처리'],[
('현재 UNORM RTV','linear 조명 결과 → PS의 LinearToSRGB → UNORM에 저장'),
('_UNORM_SRGB RTV 대안','linear 조명 결과를 그대로 출력 → GPU가 RGB를 sRGB로 인코딩'),
('피해야 할 중복','PS 인코딩 + _SRGB RTV 인코딩을 함께 쓰면 이중 변환')],[56,116])
table(['같은 밝기를 표현하는 값','예시'],[
('linear → sRGB','0.5 → 약 0.735 → 8비트 약 188'),
('변환 없이 0.5를 저장','8비트 약 128. 이를 sRGB 표시값으로 해석하면 linear 약 0.214라서 의도보다 어둡습니다.')],[74,98])
p('sRGB 인코딩은 단순히 0~1을 0~255로 바꾸는 작업이 아닙니다. 현재 함수는 낮은 구간의 선형항과 나머지 구간의 1/2.4 거듭제곱을 사용합니다. alpha에는 이 변환을 적용하지 않습니다.')
p('현재 LinearToSRGB의 saturate는 1을 넘는 하이라이트를 잘라냅니다. 이는 톤 매핑이 아니며, 이 버전에는 HDR 보존과 톤 매핑 패스가 없습니다. 노멀/높이 모드는 색 수치 관찰을 위해 이 함수 전에 반환하는 예외입니다.')
link('Microsoft 색 공간 변환과 RTV의 SRGB 형식','https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/converting-data-color-space')
link('Microsoft DXGI 형식 정의','https://learn.microsoft.com/en-us/windows/win32/api/dxgiformat/ne-dxgiformat-dxgi_format',True)

# 기본 Word 템플릿의 Title 파란 하단 테두리 등 장식 잔여물을 제거한다.
for border in list(doc.element.xpath('//w:pBdr')):
    border.getparent().remove(border)
for border in list(doc.styles.element.xpath('//w:pBdr')):
    border.getparent().remove(border)
doc.save(OUT)
print(OUT)
print('paragraphs',len(doc.paragraphs),'tables',len(doc.tables),'native equations',len(doc.element.xpath('//m:oMath')))
