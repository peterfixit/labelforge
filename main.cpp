#include <QtWidgets>
#include <QtPrintSupport/QPrinterInfo>
#include <QPdfWriter>
#include <QPageSize>
#include <QPageLayout>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QSaveFile>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QDateTime>
#include <algorithm>
#include <cmath>
#include <functional>
#include "mono_pdf.h"
#include "wifi_payload.h"

struct Media { QString code, name, key; double width, length; bool round=false, red=false; };
static const QList<Media> media = {
 {"DK-22210","White paper, continuous","29",29,0}, {"DK-22205","White paper, continuous","62",62,0},
 {"DK-22251","Black/red paper, continuous","62",62,0,false,true}, {"DK-22214","White paper, continuous","12",12,0},
 {"DK-22225","White paper, continuous","38",38,0}, {"DK-22223","White paper, continuous","50",50,0},
 {"DK-N55224","Non-adhesive paper, continuous","54",54,0}, {"DK-44205","Removable white paper, continuous","62",62,0},
 {"DK-44605","Removable yellow paper, continuous","62",62,0}, {"DK-22211","White film, continuous","29",29,0},
 {"DK-22212","White film, continuous","62",62,0}, {"DK-22606","Yellow film, continuous","62",62,0},
 {"DK-22113","Clear film, continuous","62",62,0}, {"DK-11201","Standard address","29x90",29,90},
 {"DK-11202","Shipping","62x100",62,100}, {"DK-11203","File folder","17x87",17,87},
 {"DK-11204","Multipurpose","17x54",17,54}, {"DK-11208","Large address","39x90",38,90},
 {"DK-11209","Small address","29x62",29,62}, {"DK-11221","Square","23x23",23,23},
 {"DK-11219","Round","d12",12,12,true}, {"DK-11218","Round","d24",24,24,true},
 {"DK-11207","CD/DVD round","d58",58,58,true}, {"DK-11234","Visitor badge","",60,86},
 {"Custom","Other printer / custom stock","",0,0}
};
static QString dataDir(){auto p=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); QDir().mkpath(p); return p;}
static QString logPath(){QString p=QDir::homePath()+"/Downloads/logs";QDir().mkpath(p);return p+"/labelforge-"+QDate::currentDate().toString("yyyy-MM-dd")+".log";}
static void logLine(const QString &s){QFile f(logPath());if(f.open(QIODevice::Append|QIODevice::Text)){QTextStream out(&f);out<<QDateTime::currentDateTime().toString(Qt::ISODate)<<" "<<s<<"\n";}}
static bool writeJson(const QString &p,const QJsonObject &o){QSaveFile f(p);return f.open(QIODevice::WriteOnly)&&f.write(QJsonDocument(o).toJson())>=0&&f.commit();}
static QJsonObject readJson(const QString &p){QFile f(p); if(!f.open(QIODevice::ReadOnly))return {}; return QJsonDocument::fromJson(f.readAll()).object();}
static QString encodeImage(const QImage &im){QByteArray b;QBuffer buf(&b);buf.open(QIODevice::WriteOnly);im.save(&buf,"PNG");return QString::fromLatin1(b.toBase64());}
static QImage decodeImage(const QString &s){return QImage::fromData(QByteArray::fromBase64(s.toLatin1()));}
static QImage codeImage(const QString &kind,const QString &payload){
 QTemporaryDir dir; if(!dir.isValid()||payload.isEmpty())return {};QString path=dir.filePath("code.png");
 QStringList args={"-b",kind=="QR"?"58":"20","--scale=3","--whitesp=4","--vwhitesp=4","-o",path};
 // Wi-Fi payloads contain credentials. Do not put them in the process argument list.
 if(kind=="QR" && payload.startsWith("WIFI:")) {
   QFile input(dir.filePath("wifi.txt"));
   if(!input.open(QIODevice::WriteOnly))return {};
   if(!input.setPermissions(QFileDevice::ReadOwner|QFileDevice::WriteOwner))return {};
   const QByteArray bytes=payload.toUtf8();
   if(input.write(bytes)!=bytes.size() || !input.flush())return {};
   input.close();
   args<<"-i"<<input.fileName();
 }else args<<"-d"<<payload;
 QProcess p; p.start("zint",args);
 if(!p.waitForStarted(1500)||!p.waitForFinished(3500)){p.kill();p.waitForFinished();return {};}
 if(p.exitStatus()!=QProcess::NormalExit||p.exitCode()!=0)return {};return QImage(path);
}
class Item: public QGraphicsItem {
public:
 QString kind="Text", value="Text", family="Sans Serif", color="#000000"; double w=20,h=7, pt=12;bool bold=true; QImage image;
 Item(){setFlags(ItemIsSelectable|ItemIsMovable|ItemSendsGeometryChanges);}
 QRectF boundingRect() const override{return QRectF(0,0,w,h);}
 void resize(double W,double H){prepareGeometryChange();w=W;h=H;update();}
 void paint(QPainter *p,const QStyleOptionGraphicsItem *opt,QWidget*) override {Q_UNUSED(opt);p->save();p->setClipRect(boundingRect());p->setPen(QColor(color));
  if(kind=="Text"){QFont f(family);f.setBold(bold);f.setPixelSize(qMax(1,qRound(pt*25.4/72.0*100)));p->save();p->scale(.01,.01);p->setFont(f);p->drawText(QRectF(0,0,w*100,h*100),Qt::AlignLeft|Qt::AlignVCenter|Qt::TextWordWrap,value);p->restore();}
  else if(kind=="Image"||kind=="QR"||kind=="Barcode"){if(!image.isNull()){QSizeF sz=image.size();sz.scale(w,h,Qt::KeepAspectRatio);p->setRenderHint(QPainter::SmoothPixmapTransform,kind=="Image");p->drawImage(QRectF((w-sz.width())/2,(h-sz.height())/2,sz.width(),sz.height()),image);}}
  else {QPen pen(QColor(color),0.35);p->setPen(pen);p->setBrush(Qt::NoBrush);QRectF r(.2,.2,qMax(.0,w-.4),qMax(.0,h-.4));if(kind=="Rectangle")p->drawRect(r);else if(kind=="Ellipse")p->drawEllipse(r);else if(kind=="Line")p->drawLine(QPointF(0,h/2),QPointF(w,h/2));}
  p->restore();if(isSelected()){QPen pen(QColor("#5599ff"));pen.setCosmetic(true);pen.setStyle(Qt::DashLine);p->setPen(pen);p->setBrush(Qt::NoBrush);p->drawRect(boundingRect());}
 }
 QJsonObject json() const{return {{"kind",kind},{"value",value},{"font",family},{"color",color},{"x",x()},{"y",y()},{"w",w},{"h",h},{"pt",pt},{"bold",bold},{"rotation",rotation()},{"z",zValue()},{"image",image.isNull()?QString():encodeImage(image)}};}
 static Item *from(const QJsonObject &o){auto *i=new Item;i->kind=o.value("kind").toString("Text");i->value=o.value("value").toString();i->family=o.value("font").toString("Sans Serif");i->color=o.value("color").toString("#000000");i->resize(qBound(.5,o.value("w").toDouble(20),1000.),qBound(.5,o.value("h").toDouble(7),1000.));i->pt=qBound(1.,o.value("pt").toDouble(12),144.);i->bold=o.value("bold").toBool(true);i->setPos(o.value("x").toDouble(),o.value("y").toDouble());i->setRotation(o.value("rotation").toDouble());i->setZValue(o.value("z").toDouble());i->image=decodeImage(o.value("image").toString());return i;}
};
class Scene:public QGraphicsScene {public: std::function<void()> released;using QGraphicsScene::QGraphicsScene;void mouseReleaseEvent(QGraphicsSceneMouseEvent *e)override{QGraphicsScene::mouseReleaseEvent(e);if(released)released();}};
class Window: public QMainWindow {
 Scene *scene=new Scene(this); QGraphicsView *view=new QGraphicsView(scene);QComboBox *roll=new QComboBox,*printer=new QComboBox,*orientation=new QComboBox,*ink=new QComboBox; QDoubleSpinBox *width=new QDoubleSpinBox,*length=new QDoubleSpinBox,*px=new QDoubleSpinBox,*py=new QDoubleSpinBox,*pw=new QDoubleSpinBox,*ph=new QDoubleSpinBox,*angle=new QDoubleSpinBox,*size=new QDoubleSpinBox; QSpinBox *copies=new QSpinBox;QCheckBox *cut=new QCheckBox("Cut after each label"),*bold=new QCheckBox("Bold");QLineEdit *name=new QLineEdit("Untitled"),*search=new QLineEdit;QPlainTextEdit *content=new QPlainTextEdit;QFontComboBox *font=new QFontComboBox;QListWidget *library=new QListWidget;QPushButton *print=new QPushButton("Print label"),*apply=new QPushButton("Apply properties"),*colour=new QPushButton("Black");QLabel *status=new QLabel;QGraphicsItem *paper=nullptr;QTimer autosave;bool loading=false;QString chosenColor="#000000";QList<QJsonObject> undo,redo; QJsonObject previous;QProcess *job=nullptr;QTemporaryDir *jobDir=nullptr;
 QSettings settings;QSizeF labelSize()const{return orientation->currentIndex()==0?QSizeF(length->value(),width->value()):QSizeF(width->value(),length->value());}
 const Media &stock()const{return media.at(qMax(0,roll->currentIndex()));}
 Item *selected()const{auto s=scene->selectedItems();return s.size()==1?dynamic_cast<Item*>(s.first()):nullptr;}
 void alert(const QString &m){QMessageBox::warning(this,"LabelForge",m);logLine("Warning: "+m);}
 void labelPaper(){auto s=labelSize();if(paper){scene->removeItem(paper);delete paper;} QPen pen(Qt::NoPen);QBrush brush(Qt::white);QRectF rect(0,0,s.width(),s.height());paper=stock().round?static_cast<QGraphicsItem*>(scene->addEllipse(rect,pen,brush)):static_cast<QGraphicsItem*>(scene->addRect(rect,pen,brush));paper->setZValue(-10000);scene->setSceneRect(rect.adjusted(-4,-4,4,4));view->fitInView(scene->sceneRect(),Qt::KeepAspectRatio);status->setText(QString("%1 × %2 mm • %3").arg(s.width()).arg(s.height()).arg(stock().code));}
 void configureMedia(){auto m=stock();bool old=loading;loading=true; if(m.width>0)width->setValue(m.width);width->setEnabled(m.width==0);if(m.length>0)length->setValue(m.length);length->setEnabled(m.length==0);ink->setEnabled(m.red);if(!m.red)ink->setCurrentIndex(0);loading=old;labelPaper();changed();}
 QJsonObject snapshot()const{QJsonArray a;for(auto *g:scene->items(Qt::AscendingOrder))if(auto *i=dynamic_cast<Item*>(g))a.append(i->json());return {{"format",1},{"name",name->text()},{"media",stock().code},{"width",width->value()},{"length",length->value()},{"orientation",orientation->currentIndex()},{"ink",ink->currentIndex()},{"objects",a}};}
 void changed(){if(loading)return;auto now=snapshot();if(now!=previous){if(!previous.isEmpty()){undo.append(previous);if(undo.size()>40)undo.removeFirst();}redo.clear();previous=now;}autosave.start(400);}
 void restore(const QJsonObject &o){loading=true;scene->clear();paper=nullptr;name->setText(o.value("name").toString("Untitled"));int idx=0;for(int i=0;i<media.size();++i)if(media[i].code==o.value("media").toString())idx=i;roll->setCurrentIndex(idx);width->setValue(o.value("width").toDouble(29));length->setValue(o.value("length").toDouble(75));orientation->setCurrentIndex(qBound(0,o.value("orientation").toInt(),1));configureMedia();ink->setCurrentIndex(stock().red?qBound(0,o.value("ink").toInt(),1):0);for(auto j:o.value("objects").toArray())scene->addItem(Item::from(j.toObject()));labelPaper();loading=false;previous=snapshot();properties();autosave.start(400);}
 void properties(){auto *i=selected();apply->setEnabled(i);if(!i)return;content->setPlainText(i->value);font->setCurrentFont(QFont(i->family));size->setValue(i->pt);bold->setChecked(i->bold);px->setValue(i->x());py->setValue(i->y());pw->setValue(i->w);ph->setValue(i->h);angle->setValue(i->rotation());chosenColor=i->color;colour->setText(chosenColor);}
 void add(const QString &kind,const QString &value=QString()){auto *i=new Item;i->kind=kind;i->value=value.isEmpty()?kind:value;auto s=labelSize();i->resize(qMax(1.,qMin(s.width()-4,kind=="QR"?20.:kind=="Barcode"?35.:40.)),qMax(1.,qMin(s.height()-4,kind=="QR"?20.:kind=="Barcode"?12.:8.)));i->setPos(2,2);if(kind=="QR"||kind=="Barcode"){QString v=value;bool ok=true;if(v.isEmpty())v=QInputDialog::getText(this,kind,"Content",QLineEdit::Normal,"",&ok);if(!ok||v.isEmpty()){delete i;return;}i->value=v;i->image=codeImage(kind,v);if(i->image.isNull()){delete i;alert("Code generation failed. Install the zint command-line utility and check the content.");return;}}
 if(kind=="Image"){QString p=QFileDialog::getOpenFileName(this,"Import image",{},"Images (*.png *.jpg *.jpeg *.bmp *.webp *.svg)");if(p.isEmpty()){delete i;return;}i->image=QImage(p);if(i->image.isNull()){delete i;alert("Image could not be loaded.");return;}i->value=QFileInfo(p).fileName();i->resize(qMax(1.,qMin(s.width()-4,30.)),qMax(1.,qMin(s.height()-4,25.)));}
 scene->clearSelection();scene->addItem(i);i->setZValue(1);i->setSelected(true);properties();changed();}
 void addWifi(){
   QDialog dialog(this); dialog.setWindowTitle("Wi-Fi QR code"); dialog.setMinimumWidth(460);
   QVBoxLayout layout(&dialog);
   auto *intro=new QLabel("Create a QR code guests can scan to join a Wi-Fi network.");
   intro->setWordWrap(true); layout.addWidget(intro);
   auto *form=new QFormLayout; layout.addLayout(form);
   QLineEdit ssid, password;
   ssid.setPlaceholderText("Guest network name (case sensitive)");
   password.setEchoMode(QLineEdit::Password);
   QComboBox security;
   security.addItem("WPA / WPA2 Personal (including compatible WPA3 transition)","WPA");
   security.addItem("Open network (no password)","nopass");
   security.addItem("WEP (legacy)","WEP");
   security.addItem("WPA3 Personal (SAE; device support varies)","SAE");
   QCheckBox showPassword("Show password"), hidden("Hidden network");
   form->addRow("Network name (SSID)",&ssid);
   form->addRow("Security",&security);
   form->addRow("Password",&password); form->addRow(&showPassword); form->addRow(&hidden);
   auto *notice=new QLabel("Anyone who scans the label can read its credentials. Saved labels, autosave and print history also contain the QR data. Use a guest network.");
   notice->setWordWrap(true); layout.addWidget(notice);
   QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
   auto *insert=buttons.button(QDialogButtonBox::Ok); insert->setText("Insert QR code"); layout.addWidget(&buttons);
   auto update=[&]{const bool secured=security.currentData().toString()!="nopass";
     password.setEnabled(secured);showPassword.setEnabled(secured);
     insert->setEnabled(!ssid.text().isEmpty() && (!secured || !password.text().isEmpty()));};
   connect(&ssid,&QLineEdit::textChanged,&dialog,update);
   connect(&password,&QLineEdit::textChanged,&dialog,update);
   connect(&security,&QComboBox::currentIndexChanged,&dialog,update);
   connect(&showPassword,&QCheckBox::toggled,&dialog,[&](bool shown){password.setEchoMode(shown?QLineEdit::Normal:QLineEdit::Password);});
   connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
   connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
   update();ssid.setFocus();
   if(dialog.exec()!=QDialog::Accepted)return;
   const std::string payload=wifi_qr::make(ssid.text().toUtf8().toStdString(),password.text().toUtf8().toStdString(),security.currentData().toString().toStdString(),hidden.isChecked());
   add("QR",QString::fromUtf8(payload.data(),static_cast<qsizetype>(payload.size())));
 }
 void applyProperties(){auto *i=selected();if(!i)return;QString val=content->toPlainText();if((i->kind=="QR"||i->kind=="Barcode")&&val!=i->value){auto im=codeImage(i->kind,val);if(im.isNull()){alert("Invalid code content or zint unavailable.");return;}i->image=im;}i->value=val;i->family=font->currentFont().family();i->pt=size->value();i->bold=bold->isChecked();i->color=chosenColor;i->setPos(px->value(),py->value());i->resize(pw->value(),ph->value());i->setRotation(angle->value());i->update();changed();}
 void clearDesign(){if(QMessageBox::question(this,"New label","Replace the current editor contents? Save a copy first if needed.")!=QMessageBox::Yes)return;QJsonObject o=snapshot();o["name"]="Untitled";o["objects"]=QJsonArray();auto old=previous;restore(o);undo.append(old);redo.clear();}
 void saveAs(){QString p=QFileDialog::getSaveFileName(this,"Save label",dataDir()+"/"+name->text()+".lbf","LabelForge (*.lbf)");if(p.isEmpty())return;if(!p.endsWith(".lbf"))p+=".lbf";if(!writeJson(p,snapshot()))alert("Unable to save label.");else{logLine("Label saved");refreshLibrary();}}
 void openFile(const QString &p){auto o=readJson(p);if(o.value("format").toInt()!=1){alert("Not a valid LabelForge file.");return;}auto old=previous;restore(o);undo.append(old);redo.clear();}
 void refreshLibrary(){library->clear();QString q=search->text();QDir d(dataDir());for(const auto &f:d.entryInfoList({"*.lbf"},QDir::Files,QDir::Time)){if(!f.fileName().contains(q,Qt::CaseInsensitive))continue;auto *it=new QListWidgetItem(f.completeBaseName(),library);it->setData(Qt::UserRole,f.absoluteFilePath());}QDir h(dataDir()+"/history");for(const auto &f:h.entryInfoList({"*.lbf"},QDir::Files,QDir::Time)){auto o=readJson(f.absoluteFilePath());QString t=o.value("name").toString()+" • "+f.completeBaseName();if(!t.contains(q,Qt::CaseInsensitive))continue;auto *it=new QListWidgetItem(t,library);it->setData(Qt::UserRole,f.absoluteFilePath());}}
 void templateLabel(){QStringList opts={"Blank","Text identification","Address","Equipment / serial","Date / service","Warning"};bool ok;auto t=QInputDialog::getItem(this,"Generic templates","Template",opts,0,false,&ok);if(!ok)return;auto o=snapshot();o["name"]=t;o["objects"]=QJsonArray();auto old=previous;restore(o);undo.append(old);if(t=="Blank")return;QString text=t=="Address"?"Recipient\nStreet address\nSuburb, postcode":t=="Equipment / serial"?"EQUIPMENT\nSerial: 000001":t=="Date / service"?"SERVICE DATE\n"+QDate::currentDate().toString("dd/MM/yyyy"):t=="Warning"?"WARNING\nDO NOT OPERATE":"IDENTIFICATION";add("Text",text);if(auto *i=selected()){auto s=labelSize();i->resize(qMax(1.,s.width()-4),qMax(1.,s.height()-4));i->pt=10;i->update();properties();changed();}}
 void render(QPainter &p,const QRectF &target){auto s=labelSize();auto old=scene->selectedItems();QSignalBlocker blocker(scene);scene->clearSelection();p.save();p.setClipRect(target);if(stock().round){QPainterPath path;path.addEllipse(target);p.setClipPath(path,Qt::IntersectClip);}scene->render(&p,target,QRectF(QPointF(0,0),s),Qt::IgnoreAspectRatio);p.restore();for(auto *g:old)g->setSelected(true);}
 bool pdf(const QString &p){QPdfWriter writer(p);writer.setResolution(300);QSizeF physical(width->value(),length->value());writer.setPageLayout(QPageLayout(QPageSize(physical,QPageSize::Millimeter,"Label",QPageSize::ExactMatch),QPageLayout::Portrait,QMarginsF(0,0,0,0),QPageLayout::Millimeter));QPainter painter;if(!painter.begin(&writer))return false;auto r=writer.pageLayout().fullRectPixels(300);painter.setRenderHint(QPainter::Antialiasing);if(orientation->currentIndex()==0){painter.translate(r.width(),0);painter.rotate(90);render(painter,QRectF(0,0,r.height(),r.width()));}else render(painter,QRectF(0,0,r.width(),r.height()));return painter.end();}
 bool ql29()const{return printer->currentText().contains(QRegularExpression("QL[-_ ]?800",QRegularExpression::CaseInsensitiveOption)) && qAbs(width->value()-29.)<.01 && stock().length==0;}
 bool printPdf29(const QString &path,QString &error){
  constexpr int active=306,pitch=(active+7)/8;const int full=qRound(29.*300/25.4), rows=qRound(length->value()*300/25.4), left=(full-active)/2;
  if(rows<150||rows>11811){error="29 mm continuous roll requires a cut length of 12.7–1000 mm.";return false;}
  QImage im(full,rows,QImage::Format_RGB32);if(im.isNull()){error="Could not allocate print raster.";return false;}im.fill(Qt::white);QPainter painter(&im);painter.setRenderHint(QPainter::Antialiasing);painter.setRenderHint(QPainter::TextAntialiasing);
  if(orientation->currentIndex()==0){painter.translate(full,0);painter.rotate(90);render(painter,QRectF(0,0,rows,full));}else render(painter,QRectF(0,0,full,rows));painter.end();
  std::string bits(size_t(pitch)*size_t(rows),'\0');bool clipped=false;int black=0;
  for(int y=0;y<rows;++y){const auto *line=reinterpret_cast<const QRgb*>(im.constScanLine(y));for(int x=0;x<full;++x){if(qGray(line[x])>=128)continue; if(x<left||x>=left+active){clipped=true;continue;}const int col=x-left;auto &b=bits[size_t(y)*pitch+col/8];b=char(static_cast<unsigned char>(b)|(0x80u>>(col%8)));++black;}}
  if(clipped){error="Design extends outside the QL-800 printable area. Leave at least 2 mm clear at both roll-width edges (top and bottom in landscape).";return false;}
  if(!black){error="The monochrome print raster is blank. No job was sent.";return false;}
  try{const auto bytes=labelpdf::build29(bits,rows);QSaveFile file(path);if(!file.open(QIODevice::WriteOnly)||file.write(bytes.data(),qint64(bytes.size()))!=qint64(bytes.size())||!file.commit()){error="Unable to write print PDF.";return false;}}catch(const std::exception &e){error=QString::fromUtf8(e.what());return false;}
  logLine(QString("QL-800 29mm raster: %1 x %2 dots; black pixels=%3; page width=29mm; 300dpi").arg(active).arg(rows).arg(black));return true;
 }
 void preview(){auto s=labelSize();QImage im(QSize(qMax(1,qRound(s.width()*12)),qMax(1,qRound(s.height()*12))),QImage::Format_RGB32);im.fill(Qt::white);QPainter p(&im);render(p,QRectF(im.rect()));p.end();QDialog d(this);d.setWindowTitle("Print preview — "+status->text());QVBoxLayout l(&d);QLabel v;v.setPixmap(QPixmap::fromImage(im).scaled(900,500,Qt::KeepAspectRatio,Qt::SmoothTransformation));l.addWidget(&v);QDialogButtonBox b(QDialogButtonBox::Close);l.addWidget(&b);connect(&b,&QDialogButtonBox::rejected,&d,&QDialog::reject);d.exec();}
 void refreshPrinters(){QString last=printer->currentText();if(last.isEmpty())last=settings.value("printer","QL-800").toString();printer->clear();for(auto p:QPrinterInfo::availablePrinters())printer->addItem(p.printerName());int n=printer->findText(last);if(n>=0)printer->setCurrentIndex(n);else if(printer->count())printer->setCurrentIndex(0);else printer->addItem("No CUPS printer detected");}
 void printLabel(){if(job)return;QString queue=printer->currentText();if(queue=="No CUPS printer detected"||queue.isEmpty()){alert("Install or enable a CUPS printer first.");return;}if(scene->items().size()<=1){alert("The label is blank.");return;}if(ink->currentIndex()==1){alert("Two-colour output is not enabled in this initial build. Export PDF or use a verified Brother raster driver.");return;}bool red=false;for(auto *g:scene->items())if(auto *i=dynamic_cast<Item*>(g))if(QColor(i->color)!=QColor(Qt::black))red=true;if(red){alert("Monochrome mode requires black design objects. Images are converted by the printer driver.");return;}if(QMessageBox::question(this,"Confirm media",QString("Confirm %1 is loaded in %2 and its CUPS media settings match %3 × %4 mm.\nPrint %5 copies?").arg(stock().code,queue).arg(width->value()).arg(length->value()).arg(copies->value()))!=QMessageBox::Yes)return;
 jobDir=new QTemporaryDir;if(!jobDir->isValid()){delete jobDir;jobDir=nullptr;alert("Cannot create temporary print file.");return;}QString path=jobDir->filePath("label.pdf");QString error;const bool mono29=ql29();if(!(mono29?printPdf29(path,error):pdf(path))){delete jobDir;jobDir=nullptr;alert(error.isEmpty()?"PDF generation failed.":error);return;}QStringList args={"-d",queue,"-n",QString::number(copies->value()),"-o","fit-to-page"};if(!mono29)args<<"-o"<<"media=Custom."+QString::number(width->value())+"x"+QString::number(length->value())+"mm";if(queue.contains("QL",Qt::CaseInsensitive)&&cut->isChecked())args<<"-o"<<"BrCutLabel=1"<<"-o"<<"BrCutAtEnd=ON";if(mono29&&!cut->isChecked())args<<"-o"<<"BrCutAtEnd=OFF";args<<path;logLine(QString("Print backend=%1; queue=%2; media=%3; %4x%5mm; options=%6").arg(mono29?"QL800 mono PDF":"generic PDF",queue,stock().code).arg(width->value()).arg(length->value()).arg(args.mid(0,args.size()-1).join(" ")));auto record=snapshot();record["copies"]=copies->value();job=new QProcess(this);print->setEnabled(false);auto finish=[this,record,queue](bool ok,QString details){if(!job)return;logLine(QString("Print %1; queue=%2; %3").arg(ok?"submitted":"failed",queue,details.simplified()));if(ok){QString dir=dataDir()+"/history";QDir().mkpath(dir);auto o=record;o["submitted"]=QDateTime::currentDateTime().toString(Qt::ISODate);o["queue"]=queue;writeJson(dir+"/"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")+".lbf",o);refreshLibrary();statusBar()->showMessage("Submitted to CUPS (physical output not verified)",10000);}else alert("Print submission failed: "+details);job->deleteLater();job=nullptr;delete jobDir;jobDir=nullptr;print->setEnabled(true);};connect(job,&QProcess::finished,this,[this,finish](int code,QProcess::ExitStatus es){auto msg=QString::fromLocal8Bit(job->readAllStandardOutput()+job->readAllStandardError());finish(es==QProcess::NormalExit&&code==0,msg);});connect(job,&QProcess::errorOccurred,this,[finish](QProcess::ProcessError e){if(e==QProcess::FailedToStart)finish(false,"CUPS lp command not available");});job->start("lp",args);}
 void setupSpin(QDoubleSpinBox *s,double lo,double hi,double v){s->setRange(lo,hi);s->setDecimals(2);s->setValue(v);}
 void action(QToolBar *bar,const QString &s,const QKeySequence &key,std::function<void()> f){auto *a=bar->addAction(s);a->setShortcut(key);connect(a,&QAction::triggered,this,[f]{f();});}
public:
 Window(){setWindowTitle("LabelForge — Label designer");setMinimumSize(1000,650);setStyleSheet("QMainWindow,QWidget{background:#20242b;color:#e6e9ef;} QLineEdit,QPlainTextEdit,QComboBox,QSpinBox,QDoubleSpinBox,QListWidget{background:#151a21;border:1px solid #46505f;border-radius:4px;padding:4px;} QPushButton,QToolButton{background:#303947;border:1px solid #495568;border-radius:4px;padding:6px;} QPushButton:hover,QToolButton:hover{background:#3d4c61;} QGroupBox{border:1px solid #46505f;border-radius:5px;margin-top:12px;padding-top:10px;} QGroupBox::title{subcontrol-origin:margin;left:8px;} QToolBar{spacing:5px;border:0;} QGraphicsView{background:#11151b;} QListWidget::item:selected{background:#275ba6;} QPushButton:disabled{color:#687386;}");
 auto *bar=addToolBar("File");bar->setMovable(false);action(bar,"New",QKeySequence::New,[this]{clearDesign();});action(bar,"Open",QKeySequence::Open,[this]{auto p=QFileDialog::getOpenFileName(this,"Open label",dataDir(),"LabelForge (*.lbf)");if(!p.isEmpty())openFile(p);});action(bar,"Save as",QKeySequence::Save,[this]{saveAs();});action(bar,"Undo",QKeySequence::Undo,[this]{if(undo.isEmpty())return;redo.append(snapshot());restore(undo.takeLast());});action(bar,"Redo",QKeySequence::Redo,[this]{if(redo.isEmpty())return;undo.append(snapshot());restore(redo.takeLast());});action(bar,"Duplicate",QKeySequence("Ctrl+D"),[this]{if(auto *i=selected()){auto *j=Item::from(i->json());j->moveBy(1,1);scene->clearSelection();scene->addItem(j);j->setSelected(true);changed();}});action(bar,"Preview",QKeySequence(),[this]{preview();});action(bar,"Export PDF",QKeySequence(),[this]{auto p=QFileDialog::getSaveFileName(this,"Export PDF",QDir::homePath()+"/label.pdf","PDF (*.pdf)");if(!p.isEmpty()){if(!p.endsWith(".pdf"))p+=".pdf";QString error;if(!(ql29()?printPdf29(p,error):pdf(p)))alert(error.isEmpty()?"PDF export failed.":error);}});
 auto *split=new QSplitter;setCentralWidget(split);auto *left=new QWidget;auto *ll=new QVBoxLayout(left);ll->addWidget(new QLabel("LABEL LIBRARY & HISTORY"));search->setPlaceholderText("Search saved labels");ll->addWidget(search);auto *templates=new QPushButton("Generic templates");ll->addWidget(templates);ll->addWidget(library);auto *mediaList=new QListWidget;ll->addWidget(new QLabel("COMPATIBLE MEDIA"));for(auto m:media)mediaList->addItem(m.code+" • "+(m.width?QString::number(m.width)+" mm":"custom")+" • "+m.name);ll->addWidget(mediaList);left->setMinimumWidth(230);split->addWidget(left);
 auto *middle=new QWidget;auto *ml=new QVBoxLayout(middle);ml->addWidget(name);auto *tools=new QHBoxLayout;for(QString k:{"Text","QR","Wi-Fi QR","Barcode","Image","Rectangle","Ellipse","Line"}){auto *b=new QPushButton(k);tools->addWidget(b);connect(b,&QPushButton::clicked,this,[this,k]{if(k=="Wi-Fi QR")addWifi();else add(k);});}auto *del=new QPushButton("Delete");tools->addWidget(del);connect(del,&QPushButton::clicked,this,[this]{for(auto *g:scene->selectedItems()){scene->removeItem(g);delete g;}changed();});ml->addLayout(tools);view->setRenderHint(QPainter::Antialiasing);view->setDragMode(QGraphicsView::RubberBandDrag);ml->addWidget(view,1);auto *zoom=new QHBoxLayout;auto *minus=new QPushButton("−"),*plus=new QPushButton("+"),*fit=new QPushButton("Fit label");zoom->addWidget(minus);zoom->addWidget(plus);zoom->addWidget(fit);zoom->addStretch();zoom->addWidget(status);ml->addLayout(zoom);connect(minus,&QPushButton::clicked,this,[this]{view->scale(.8,.8);});connect(plus,&QPushButton::clicked,this,[this]{view->scale(1.25,1.25);});connect(fit,&QPushButton::clicked,this,[this]{view->fitInView(scene->sceneRect(),Qt::KeepAspectRatio);});split->addWidget(middle);
 auto *right=new QWidget;auto *rl=new QVBoxLayout(right);auto *pg=new QGroupBox("Printer and media");auto *pf=new QFormLayout(pg);pf->addRow("Printer",printer);auto *refresh=new QPushButton("Refresh printers");pf->addRow(refresh);for(auto m:media)roll->addItem(m.code+" — "+m.name);pf->addRow("Media",roll);setupSpin(width,1,300,29);setupSpin(length,12,1000,75);pf->addRow("Roll width (mm)",width);pf->addRow("Cut length (mm)",length);orientation->addItems({"Landscape","Portrait"});pf->addRow("Orientation",orientation);ink->addItems({"Monochrome","Black/red (PDF only)"});pf->addRow("Ink",ink);copies->setRange(1,999);copies->setValue(1);pf->addRow("Copies",copies);cut->setChecked(true);pf->addRow(cut);rl->addWidget(pg);
 auto *og=new QGroupBox("Object properties");auto *of=new QFormLayout(og);content->setMaximumHeight(75);of->addRow("Content",content);of->addRow("Font",font);setupSpin(size,1,144,12);of->addRow("Font (pt)",size);of->addRow(bold);of->addRow("Colour",colour);for(auto s:{px,py})setupSpin(s,-1000,1000,0);for(auto s:{pw,ph})setupSpin(s,.5,1000,10);setupSpin(angle,-360,360,0);of->addRow("X (mm)",px);of->addRow("Y (mm)",py);of->addRow("Width (mm)",pw);of->addRow("Height (mm)",ph);of->addRow("Rotation",angle);of->addRow(apply);rl->addWidget(og);rl->addStretch();print->setStyleSheet("background:#1765d6;font-weight:bold;padding:12px;");rl->addWidget(print);auto *scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setWidget(right);scroll->setMinimumWidth(305);split->addWidget(scroll);split->setStretchFactor(1,1);split->setSizes({245,700,335});
 connect(refresh,&QPushButton::clicked,this,[this]{refreshPrinters();});connect(roll,&QComboBox::currentIndexChanged,this,[this, mediaList](int n){if(n<0)return;{QSignalBlocker blocker(mediaList);mediaList->setCurrentRow(n);}configureMedia();});connect(mediaList,&QListWidget::currentRowChanged,this,[this](int n){if(n>=0)roll->setCurrentIndex(n);});for(auto s:{width,length})connect(s,&QDoubleSpinBox::valueChanged,this,[this]{if(!loading){labelPaper();changed();}});connect(orientation,&QComboBox::currentIndexChanged,this,[this]{if(!loading){labelPaper();changed();}});connect(ink,&QComboBox::currentIndexChanged,this,[this]{changed();});connect(name,&QLineEdit::textEdited,this,[this]{changed();});connect(scene,&QGraphicsScene::selectionChanged,this,[this]{properties();});scene->released=[this]{properties();changed();};connect(apply,&QPushButton::clicked,this,[this]{applyProperties();});connect(colour,&QPushButton::clicked,this,[this]{if(stock().red){chosenColor=chosenColor=="#000000"?"#d00000":"#000000";colour->setText(chosenColor);}else{chosenColor="#000000";colour->setText(chosenColor);}});connect(templates,&QPushButton::clicked,this,[this]{templateLabel();});connect(library,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *i){openFile(i->data(Qt::UserRole).toString());});connect(search,&QLineEdit::textChanged,this,[this]{refreshLibrary();});connect(print,&QPushButton::clicked,this,[this]{printLabel();});autosave.setSingleShot(true);connect(&autosave,&QTimer::timeout,this,[this]{if(!writeJson(dataDir()+"/last.json",snapshot()))logLine("Autosave failed");});refreshPrinters();copies->setValue(settings.value("copies",1).toInt());cut->setChecked(settings.value("cut",true).toBool());auto last=readJson(dataDir()+"/last.json");if(last.isEmpty()){configureMedia();previous=snapshot();}else restore(last);undo.clear();redo.clear();{QSignalBlocker blocker(mediaList);mediaList->setCurrentRow(roll->currentIndex());}refreshLibrary();properties();logLine("Application started");QTimer::singleShot(0,this,[this]{view->fitInView(scene->sceneRect(),Qt::KeepAspectRatio);});
 }
 void closeEvent(QCloseEvent *e)override{if(job){QMessageBox::information(this,"Printing","Print submission is still in progress.");e->ignore();return;}if(!writeJson(dataDir()+"/last.json",snapshot())){alert("Last label could not be saved.");e->ignore();return;}settings.setValue("printer",printer->currentText());settings.setValue("copies",copies->value());settings.setValue("cut",cut->isChecked());logLine("Application closed");QMainWindow::closeEvent(e);}
};
int main(int argc,char **argv){QApplication app(argc,argv);QCoreApplication::setOrganizationName("LabelForge");QCoreApplication::setApplicationName("LabelForge");QCoreApplication::setApplicationVersion("0.1.3");Window w;w.showMaximized();return app.exec();}
