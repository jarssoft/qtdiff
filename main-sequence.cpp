#include <QGuiApplication>
#include <QImage>
#include <QDebug>
#include <QStringList>
#include <QElapsedTimer>

#include <cstdio>
#include <cstdlib>
#include <vector>

const float PAKOPISTE_Y = 123.0f;   // pituus = 0
const float VAIHE       = 828.0f - 123.0f;   // 705
const float KERROIN     = 0.252f;   // kerroin viiteetäisyydellä y = 828

// ---------- Yleinen skaalausfunktio ----------
// Skaalaa minkä tahansa pituuden perspektiiviin kohdassa y.
// Voidaan kutsua mistä tahansa: skaalaaPituus(y, length)
float skaalaaPituus(float y, float length) {
    float d = y - PAKOPISTE_Y;
    if (d <= 0.0f) return 0.0f;
    return length * (d / VAIHE) * KERROIN;
}

// (828−123)×x=175;(318−123)×x=50;(432−123)×x=78; (175−50)

const uint8_t KENTTA_AUR[]  = {180, 155, 136};
const uint8_t KENTTA_VAR[]  = {102, 118, 129};
const uint8_t KEL_VAR[] = {100,  90,  41};
const uint8_t KEL_AUR[] = {244, 242, 125};
const uint8_t SIN_VAR[] = { 28,  40,  61};
const uint8_t SIN_KES[] = { 77,  95, 136};
const uint8_t SIN_AUR[] = {143, 162, 204};
const uint8_t KYP_VAR[] = { 43,  60,  82};
const uint8_t KYP_KES[] = {129, 163, 185};
const uint8_t KYP_AUR[] = {222, 236, 243};

static const int sequenceCount = 4;
static const int maxColorCount = 6;

struct Askel {

    const uint8_t *color;
    float param;   // pituus/kesto etäisyydelle y = 828

    // Kääremetodi: skaalaa tämän askelen oma pituus.
    float scaledLenght(float y) const {
        return skaalaaPituus(y, param);
    }

};

static const Askel sequenceColors[sequenceCount][maxColorCount] = {
    {
        {KENTTA_AUR, 0}, {KEL_VAR, 1}, {KEL_AUR, 20}, {KENTTA_AUR, 1}, {KENTTA_AUR, 1}, {KENTTA_AUR, 1}
    },
    //{
    //    //Sininen
    //    {KENTTA, 0}, {SIN_VAR, 1}, {SIN_KES, 5}, {SIN_AUR, 5}, {KENTTA, 1}, {KENTTA, 1}
    //},
    {

        //{KENTTA, 0}, {SIN_VAR, 10}, {KENTTA, 13}, {SIN_VAR, 13}, {SIN_KES, 6}, {KENTTA, 6}

        //Ajajärvi, jalat kiinni
        {KENTTA_AUR, 0}, {SIN_VAR, 13}, {SIN_KES, 17}, {SIN_VAR, 7}, {SIN_KES, 8}, {KENTTA_AUR, 8}
    },
    {

        //{KENTTA, 0}, {SIN_VAR, 10}, {KENTTA, 13}, {SIN_VAR, 13}, {SIN_KES, 6}, {KENTTA, 6}

        //Ajajärvi, jalat kiinni
        {KENTTA_VAR, 0}, {SIN_VAR, 13}, {SIN_KES, 17}, {SIN_VAR, 7}, {SIN_KES, 8}, {KENTTA_VAR, 8}
    },

    {

        //{KENTTA, 0}, {SIN_VAR, 10}, {KENTTA, 13}, {SIN_VAR, 13}, {SIN_KES, 6}, {KENTTA, 6}

        //Jalka
        {KENTTA_AUR, 0}, {SIN_VAR, 10}, {SIN_KES, 6}, {KENTTA_AUR, 6}, {KENTTA_AUR, 0}, {KENTTA_AUR, 8}
    },
    /*{
        //Ajajärvi, jalat auki
        {KENTTA, 0}, {KYP_VAR, 15}, {KYP_KES, 11}, {KYP_AUR, 4}, {KENTTA, 9}, {KENTTA, 1}
    }*/
};

static const int sequenceLengths[sequenceCount] = {4, 6, 6, 4};



static const int fitIterations = 1000;

static int partCost(const QRgb *row, int y, int s, int c, int p, const int *xs, int length)
{
    const int dr = qRed(row[p]) - sequenceColors[s][c].color[0];
    const int dg = qGreen(row[p]) - sequenceColors[s][c].color[1];
    const int db = qBlue(row[p]) - sequenceColors[s][c].color[2];
    int cost = dr * dr + dg * dg + db * db;
    const double lengthWeight = skaalaaPituus(y, 20.0f);

    if (c > 0) {
        const int lengthDiff = p - xs[c - 1] - sequenceColors[s][c].scaledLenght(y);
        cost += lengthWeight * lengthDiff * lengthDiff;
    }

    if (c < length - 1) {
        const int lengthDiff = xs[c + 1] - p - sequenceColors[s][c + 1].scaledLenght(y);
        cost += lengthWeight * lengthDiff * lengthDiff;
    }

    return cost;
}

static int totalDistance(const QRgb *row, int y, int s, const int *xs, int length)
{
    int total = 0;

    for (int c = 0; c < length; ++c) {
        const QRgb pixel = row[xs[c]];
        const int dr = qRed(pixel) - sequenceColors[s][c].color[0];
        const int dg = qGreen(pixel) - sequenceColors[s][c].color[1];
        const int db = qBlue(pixel) - sequenceColors[s][c].color[2];

        total += dr * dr + dg * dg + db * db;
        const double lengthWeight = skaalaaPituus(y, 20.0f);

        if (c > 0) {
            const int lengthDiff = xs[c] - xs[c - 1] - sequenceColors[s][c].scaledLenght(y);
            total += lengthWeight * lengthDiff * lengthDiff;
        }
    }

    return total;
}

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

    for (int y = 250; y < inputRgb.height(); ++y) {
        const QRgb *rowInput = reinterpret_cast<const QRgb *>(inputRgb.constScanLine(y));
        QRgb *rowResult = reinterpret_cast<QRgb *>(result.scanLine(y));

        bool has[sequenceCount][maxColorCount] = {};
        int savedDistance[sequenceCount][maxColorCount] = {};
        int savedX[sequenceCount][maxColorCount] = {};
        std::vector<char> painted(inputRgb.width(), 0);

        const double lengthWeight = skaalaaPituus(y, 20.0f);


        for (int x = 0; x < inputRgb.width(); ++x) {
            const int red = qRed(rowInput[x]);
            const int green = qGreen(rowInput[x]);
            const int blue = qBlue(rowInput[x]);

            if (!painted[x]) {
                rowResult[x] = rowInput[x];
            }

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
                                                    : x - savedX[s][c - 1] - sequenceColors[s][c].scaledLenght(y);
                    const int lengthCost = lengthWeight * lengthDiff * lengthDiff;

                    const int dr = red - sequenceColors[s][c].color[0];
                    const int dg = green - sequenceColors[s][c].color[1];
                    const int db = blue - sequenceColors[s][c].color[2];
                    const int candidate = prefix + lengthCost + dr * dr + dg * dg + db * db;

                    const bool slide = (c == 0) && sequenceLengths[s] > 1
                                       && candidate < markThreshold / (sequenceLengths[s] + 7);

                    if (!has[s][c] || candidate < savedDistance[s][c] || slide) {
                        has[s][c] = true;
                        savedDistance[s][c] = candidate;
                        savedX[s][c] = x;

                        if (c == sequenceLengths[s] - 1 && candidate < markThreshold) {
                            int xs[maxColorCount];

                            for (int k = 0; k < sequenceLengths[s]; ++k) {
                                xs[k] = savedX[s][k];
                            }

                            const int sumBefore = totalDistance(rowInput, y, s, xs, sequenceLengths[s]);

                            for (int iter = 0; iter < fitIterations; ++iter) {
                                bool moved = false;

                                for (int k = 0; k < sequenceLengths[s]; ++k) {
                                    int bestCost = partCost(rowInput, y, s, k, xs[k], xs, sequenceLengths[s]);
                                    int bestX = xs[k];

                                    if (xs[k] > 0) {
                                        const int cost = partCost(rowInput, y, s, k, xs[k] - 1, xs, sequenceLengths[s]);

                                        if (cost < bestCost) {
                                            bestCost = cost;
                                            bestX = xs[k] - 1;
                                        }
                                    }

                                    if (xs[k] + 1 < inputRgb.width()) {
                                        const int cost = partCost(rowInput, y, s, k, xs[k] + 1, xs, sequenceLengths[s]);

                                        if (cost < bestCost) {
                                            bestX = xs[k] + 1;
                                        }
                                    }

                                    if (bestX != xs[k]) {
                                        xs[k] = bestX;
                                        moved = true;
                                    }
                                }

                                if (!moved) {
                                    break;
                                }
                            }

                            const int sumAfter = totalDistance(rowInput, y, s, xs, sequenceLengths[s]);

                            for (int k = 0; k < sequenceLengths[s] - 1; ++k) {
                                rowResult[xs[k]] = qRgb(0, 255, 0);
                                painted[xs[k]] = 1;
                            }

                            rowResult[xs[sequenceLengths[s] - 1]] = qRgb(255, 0, 0);
                            painted[xs[sequenceLengths[s] - 1]] = 1;

                            std::printf("%d", y);

                            for (int k = 0; k < sequenceLengths[s]; ++k) {
                                std::printf(" %d", xs[k]);
                            }

                            std::printf(" %d %d\n", sumBefore, sumAfter);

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
