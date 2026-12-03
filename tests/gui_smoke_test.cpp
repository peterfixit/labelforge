#define main labelforge_application_main
#include "../main.cpp"
#undef main

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    QStandardPaths::setTestModeEnabled(true);
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("LabelForgeSmokeTest");
    QCoreApplication::setApplicationName("LabelForgeSmokeTest");

    Window window;
    window.show();
    app.processEvents();

    const auto payload = QString::fromStdString(
        wifi_qr::make("LabelForge Test", "synthetic-only-123", "WPA", false));
    const QImage qr = codeImage("QR", payload);
    if (!window.isVisible() || qr.isNull() || !qr.save(QString::fromUtf8(argv[1]))) {
        qCritical() << "Editor startup or local QR generation failed";
        return 1;
    }
    auto printBitmap = std::string(39 * 300, '\0');
    for (int y = 50; y < 250; ++y) printBitmap[y * 39 + 10] = char(0xff);
    const auto pdf = labelpdf::build29(printBitmap, 300);
    QFile output(QString::fromUtf8(argv[1]) + ".pdf");
    if (!output.open(QIODevice::WriteOnly) ||
        output.write(pdf.data(), static_cast<qint64>(pdf.size())) != static_cast<qint64>(pdf.size())) return 1;
    return 0;
}
