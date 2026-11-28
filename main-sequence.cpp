#include <QGuiApplication>
#include <QImage>
#include <QDebug>
#include <QStringList>
#include <QElapsedTimer>

#include <cstdlib>

static const int colorCount = 5;

static const int sequenceColors[colorCount][3] = {
    {180, 155, 136},

    //Keltainen
    //{100, 90, 41},
    //{244, 242, 125},

    //Sininen
    {28, 40, 61},
    {77, 95, 136},
    {143, 162, 204},

    {180, 155, 136},
};

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    const QStringList args = app.arguments();

    if (args.size() != 3) {
        qWarning() << "Käyttö:" << args.first() << "<kuva.png> <tulos.png>";
        return EXIT_FAILURE;
    }

    const QString inputPath = args.at(1);
    const QString outputPath = args.at(2);

    QImage inputImage(inputPath);

    if (inputImage.isNull()) {
        qWarning() << "Kuvan lataus ei onnistunut:" << inputPath;
        return EXIT_FAILURE;
    }

    QImage inputRgb = inputImage.convertToFormat(QImage::Format_RGB32);

    QImage result(inputRgb.size(), QImage::Format_RGB32);

    const int markThreshold = 2500;

    QElapsedTimer iterationTimer;
    iterationTimer.start();

    for (int y = 0; y < inputRgb.height(); ++y) {
        const QRgb *rowInput = reinterpret_cast<const QRgb *>(inputRgb.constScanLine(y));
        QRgb *rowResult = reinterpret_cast<QRgb *>(result.scanLine(y));

        bool has[colorCount] = {};
        int savedDistance[colorCount] = {};

        for (int x = 0; x < inputRgb.width(); ++x) {
            const int red = qRed(rowInput[x]);
            const int green = qGreen(rowInput[x]);
            const int blue = qBlue(rowInput[x]);

            for (int c = 0; c < colorCount; ++c) {
                if (has[c]) {
                    savedDistance[c]+=10;
                }
            }

            rowResult[x] = rowInput[x];

            for (int c = colorCount - 1; c >= 0; --c) {
                const bool prefixOk = (c == 0) || has[c - 1];

                if (!prefixOk) {
                    continue;
                }

                const int prefix = (c == 0) ? 0 : savedDistance[c - 1];

                if (prefix >= markThreshold) {
                    continue;
                }

                const int dr = red - sequenceColors[c][0];
                const int dg = green - sequenceColors[c][1];
                const int db = blue - sequenceColors[c][2];
                const int candidate = prefix + dr * dr + dg * dg + db * db;

                if (!has[c] || candidate < savedDistance[c]) {
                    has[c] = true;
                    savedDistance[c] = candidate;

                    if (c == colorCount - 1 && candidate < markThreshold) {
                        rowResult[x] = qRgb(255, 0, 0);

                        for (int k = 0; k < colorCount; ++k) {
                            has[k] = false;
                            savedDistance[k] = 0;
                        }

                        break;
                    }
                }
            }
        }
    }

    const double iterationSeconds = iterationTimer.nsecsElapsed() / 1000000000.0;

    if (!result.save(outputPath, "PNG")) {
        qWarning() << "Tulokuvan tallennus ei onnistunut:" << outputPath;
        return EXIT_FAILURE;
    }

    qDebug() << "Tuloskuva tallennettu:" << outputPath
             << "(" << result.width() << "x" << result.height() << ")";

    qDebug() << "Koko näytön iteraatio kesti:" << iterationSeconds << "s";

    return EXIT_SUCCESS;
}
