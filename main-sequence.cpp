#include <QGuiApplication>
#include <QImage>
#include <QDebug>
#include <QStringList>
#include <QElapsedTimer>

#include <cstdio>
#include <cstdlib>

static const int sequenceCount = 2;
static const int maxColorCount = 5;

static const int sequenceColors[sequenceCount][maxColorCount][4] = {
    {
        //Keltainen
        {180, 155, 136, 0},
        {100, 90, 41, 20},
        {244, 242, 125, 20},
        {180, 155, 136, 20},
        {180, 155, 136, 20}
    },
    {
        //Sininen
        {180, 155, 136, 0},
        {28, 40, 61, 5},
        {77, 95, 136, 5},
        {143, 162, 204, 5},
        {180, 155, 136, 5}
    }
};

static const int sequenceLengths[sequenceCount] = {4, 5};

static const int lengthWeight = 20;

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

    const int markThreshold = 6000;

    QElapsedTimer iterationTimer;
    iterationTimer.start();

    for (int y = 0; y < inputRgb.height(); ++y) {
        const QRgb *rowInput = reinterpret_cast<const QRgb *>(inputRgb.constScanLine(y));
        QRgb *rowResult = reinterpret_cast<QRgb *>(result.scanLine(y));

        bool has[sequenceCount][maxColorCount] = {};
        int savedDistance[sequenceCount][maxColorCount] = {};
        int savedX[sequenceCount][maxColorCount] = {};

        for (int x = 0; x < inputRgb.width(); ++x) {
            const int red = qRed(rowInput[x]);
            const int green = qGreen(rowInput[x]);
            const int blue = qBlue(rowInput[x]);

            rowResult[x] = rowInput[x];

            for (int s = 0; s < sequenceCount; ++s) {
                for (int c = sequenceLengths[s] - 1; c >= 0; --c) {
                    const bool prefixOk = (c == 0) || has[s][c - 1];

                    if (!prefixOk) {
                        continue;
                    }

                    const int prefix = (c == 0) ? 0 : savedDistance[s][c - 1];

                    if (prefix >= markThreshold) {
                        continue;
                    }

                    const int lengthDiff = (c == 0) ? 0
                                                    : x - savedX[s][c - 1] - sequenceColors[s][c][3];
                    const int lengthCost = lengthWeight * lengthDiff * lengthDiff;

                    const int dr = red - sequenceColors[s][c][0];
                    const int dg = green - sequenceColors[s][c][1];
                    const int db = blue - sequenceColors[s][c][2];
                    const int candidate = prefix + lengthCost + dr * dr + dg * dg + db * db;

                    const bool slide = (c == 0) && has[s][0] && sequenceLengths[s] > 1
                                       && candidate < (markThreshold/(sequenceLengths[s]+7))
                                       && dr * dr + dg * dg + db * db
                                              < (red - sequenceColors[s][1][0]) * (red - sequenceColors[s][1][0])
                                                    + (green - sequenceColors[s][1][1]) * (green - sequenceColors[s][1][1])
                                                    + (blue - sequenceColors[s][1][2]) * (blue - sequenceColors[s][1][2]);

                    if (!has[s][c] || candidate < savedDistance[s][c] || slide) {
                        has[s][c] = true;
                        savedDistance[s][c] = candidate;
                        savedX[s][c] = x;

                        if (c == sequenceLengths[s] - 1 && candidate < markThreshold) {
                            for (int k = 0; k < sequenceLengths[s] - 1; ++k) {
                                rowResult[savedX[s][k]] = qRgb(0, 255, 0);
                                std::printf("%d %d\n", savedX[s][k], y);
                            }

                            rowResult[x] = qRgb(255, 0, 0);
                            std::printf("%d %d\n", x, y);

                            for (int k = 0; k < sequenceLengths[s]; ++k) {
                                has[s][k] = false;
                                savedDistance[s][k] = 0;
                            }

                            break;
                        }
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
