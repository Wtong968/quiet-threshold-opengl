from pathlib import Path
from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.shared import Inches, Pt, RGBColor
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

root = Path(__file__).resolve().parent
doc = Document()
sec = doc.sections[0]
sec.page_width, sec.page_height = Inches(8.27), Inches(11.69)
sec.top_margin, sec.bottom_margin = Inches(.8), Inches(.75)
sec.left_margin, sec.right_margin = Inches(.85), Inches(.85)
for name in ("Normal", "Title", "Heading 1", "Heading 2", "Caption"):
    style = doc.styles[name]
    style.font.name = "Microsoft YaHei"
    style.element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "Microsoft YaHei")
    style.font.color.rgb = RGBColor.from_string("30362D")
doc.styles["Normal"].font.size = Pt(11)
doc.styles["Normal"].paragraph_format.space_after = Pt(8)
doc.styles["Normal"].paragraph_format.line_spacing = 1.3
doc.styles["Title"].font.size = Pt(26)
doc.styles["Heading 1"].font.size = Pt(19)
doc.styles["Heading 2"].font.size = Pt(14)
doc.styles["Caption"].font.size = Pt(10)
footer = sec.footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
footer.add_run("静默阈值  /  ")
field = OxmlElement("w:fldSimple")
field.set(qn("w:instr"), "PAGE")
footer._p.append(field)

doc.add_heading("静默阈值", 0)
doc.add_paragraph("Quiet Threshold  ·  第一人称低恐场景项目说明")
doc.add_heading("场景概述", 1)
doc.add_paragraph("场景由连续的办公式走廊、缓坡和宽阔交汇区组成。玩家从第一视角探索相互连通的空间。重复的墙纸、灯具和门牌让环境显得熟悉，方向感却随转角逐渐减弱。")
doc.add_heading("操作方式", 1)
doc.add_paragraph("W、A、S、D 控制移动，鼠标控制视角，Esc 退出。右上角地图显示通路和当前位置。窗口标题周期显示帧率与相机坐标。")
doc.add_heading("设计目标", 1)
doc.add_paragraph("通过照明变化、重复标识、封闭门和远处雾气营造安静的不确定感。灯具保持稳定亮度，场景没有突然强闪或血腥内容。")
doc.add_page_break()
doc.add_heading("实现方式", 1)
for title, body in [
    ("布局与地面", "程序随机生成连通的网格通路，增加额外连接和两处宽阔交汇区。地面高度随纵向坐标变化，形成平地与缓坡。相机高度跟随地面，移动前以半径采样检查通路边界。"),
    ("几何与材质", "墙体、地面、顶棚、灯具、门和标牌均由代码生成顶点。独立的顶点与片元着色器在运行时从磁盘读取并编译。墙纸花纹、地毯编织和顶棚网格通过着色器计算。"),
    ("光照与雾", "灯具对应点光源，渲染时选取相机附近的六个光源，按距离衰减计算漫反射。指数雾降低远处细节的清晰度。不同区域使用暖色和冷绿色照明。"),
    ("实现与复现", "使用 C++、OpenGL 3.3 Core、GLAD、GLFW 和 GLM。普通启动随机生成布局。文中六张画面由程序以种子 73219 渲染采集，便于复现。"),
]:
    doc.add_heading(title, 2)
    doc.add_paragraph(body)

shots = [
    ("01  暖光走廊", "重复与纵深", "暖色荧光灯照亮墙纸和地毯，远端逐渐融入雾中。连续的顶灯与地毯接缝强化走廊纵深，重复节奏让尽头难以判断。"),
    ("02  宽阔交汇区", "方向感与空间变化", "交汇区放宽通道，允许从侧面同时看到转角、灯具与标牌。空间突然展开，视野增加，多个可能的前进方向带来轻微不确定感。"),
    ("03  缓坡通道", "高度变化", "缓坡连接不同高度的地面，墙脚和顶棚随坡度连续变化。略向下的视线突出地面走势，细微的高度变化让熟悉的走廊产生偏移感。"),
    ("04  冷色交汇区", "冷暖照明与暗处", "冷绿色灯光改变墙面和顶棚的色调，部分灯具保持熄灭。亮区与暗区并置，交汇区远端的低对比度遮住细节，形成安静的压迫感。"),
    ("05  封闭服务门", "不可进入的边界", "深色门框、门把和小型指示灯暗示此处曾有人使用。门被设计为封闭的墙面装饰，无法穿过，给探索者留下空间用途的想象。"),
    ("06  冷光长廊", "色温与重复标牌", "冷光长廊保留相同的墙纸与顶灯结构，色温变化让区域具有独立识别度。重复的标牌提供局部定位，远处雾气削弱整体方向线索。"),
]
for i, (title, design, description) in enumerate(shots, 1):
    doc.add_page_break()
    doc.add_heading(title, 1)
    doc.add_picture(str(root / "captures" / f"scene_{i}.png"), width=Inches(6.55))
    p = doc.add_paragraph(f"图 {i}  程序实际渲染画面", "Caption")
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    doc.add_heading(design, 2)
    doc.add_paragraph(description)
doc.save(root / "项目说明.docx")
