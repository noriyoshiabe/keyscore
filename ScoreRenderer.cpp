#include "ScoreRenderer.h"
#include "Document.h"
#include "Glyph.h"
#include "Util.h"
#include "FontManager.h"

#include <print>
#include <vector>

std::unordered_map<char32_t, QPainterPath> ScoreRenderer::qPathCaches;

ScoreRenderer::ScoreRenderer()
{
    auto documentResult = Document::load("./HelloWorld.mnx");
    if (!documentResult) {
        std::println(stderr, "Document::load() failed.: {}", documentResult.error());
        return;
    }

    std::println(stderr, "{}", documentResult.value().dump());

    document = documentResult.value();
}

void ScoreRenderer::render(QPainter *painter)
{
    auto &fm = FontManager::instance();

    painter->translate(50.0, 100.0);
    painter->scale(10, -10);

    painter->setPen(QPen(Qt::black, fm.engravingDefaults.staffLineThickness));

    painter->drawLine(QPointF(0, -1.0f), QPointF(50, -1.0f));
    painter->drawLine(QPointF(0,  0.0f), QPointF(50,  0.0f));
    painter->drawLine(QPointF(0,  1.0f), QPointF(50,  1.0f));
    painter->drawLine(QPointF(0,  2.0f), QPointF(50,  2.0f));
    painter->drawLine(QPointF(0,  3.0f), QPointF(50,  3.0f));


    BarlineType barline;
    TimeSignature time;

    for (auto measure : document.global.measures) {
        if (measure.barline) {
            barline = measure.barline.value().type;
        }
        if (measure.time) {
            time = measure.time.value();
        }
    }

    float currentX = 0;
    Glyph g;

    currentX += 0.5;

    bool hasTimeSignatureRendered = false;

    for (auto part : document.parts) {
        for (auto measure : part.measures) {
            for (auto pClef : measure.clefs.value_or(std::vector<PositionedClef>{})) {
                painter->save();
                painter->translate(currentX, pClef.clef.staffPosition * 0.5 + 1);

                switch (pClef.clef.sign) {
                case ClefSign::G:
                    g = fm.glyphs[GlyphID::gClef];
                    break;
                default:
                    break;
                }

                drawGlyph(painter, g);
                currentX += g.advanceWidth;

                currentX += 0.5;

                painter->restore();

                if (!hasTimeSignatureRendered) {
                    painter->save();
                    painter->translate(currentX, 0);
                    g = fm.glyphs[GlyphID::timeSig4];
                    drawGlyph(painter, g);

                    painter->translate(0, 2);
                    g = fm.glyphs[GlyphID::timeSig4];
                    drawGlyph(painter, g);
                    painter->restore();

                    currentX += g.advanceWidth;

                    currentX += 1.2;

                    hasTimeSignatureRendered = true;
                }
            }

            for (auto sequence : measure.sequences) {
                for (auto content : sequence.content) {
                    std::visit(util::overloaded {
                        [&](const Event &e) {
                            switch (e.duration.base) {
                            case NoteValueBase::whole:
                                g = fm.glyphs[GlyphID::noteheadWhole];
                                break;
                            default:
                                break;
                            }

                            for (auto note : e.notes.value_or(std::vector<Note>{})) {
                                int y = 0;

                                switch (note.pitch.step) {
                                case NoteStep::C:
                                    y = -2;
                                    break;
                                default:
                                    break;
                                }

                                painter->save();
                                painter->translate(currentX, y);

                                drawGlyph(painter, g);

                                float ledgerLineLeft = g.bBox.SW.x - fm.engravingDefaults.legerLineExtension;
                                float ledgerLineRight = g.bBox.NE.x + fm.engravingDefaults.legerLineExtension;

                                painter->setPen(QPen(Qt::black, fm.engravingDefaults.legerLineThickness));
                                painter->drawLine(QPointF(ledgerLineLeft, 0), QPointF(ledgerLineRight, 0));

                                painter->restore();
                            }

                            currentX += g.advanceWidth;

                            currentX += std::pow(4, 0.6) * 2;
                        },
                    }, content);
                }

                painter->save();
                painter->translate(currentX, 0);

                painter->setPen(QPen(Qt::black, fm.engravingDefaults.thinBarlineThickness));
                painter->drawLine(QPointF(0, -1), QPointF(0, 3));

                painter->restore();
            }
        }
    }

}

void ScoreRenderer::drawGlyph(QPainter *painter, Glyph &glyph, const QBrush &brush)
{
    painter->fillPath(qPathFromGlyph(glyph), brush);
}

QPainterPath ScoreRenderer::qPathFromGlyph(Glyph &glyph)
{
    if (auto it = qPathCaches.find(glyph.codepoint); it != qPathCaches.end()) {
        return it->second;
    }

    QPainterPath qPath;

    for (const auto& cmd : glyph.path) {
        std::visit(util::overloaded {
            [&](const MoveTo &c) {
                qPath.moveTo(c.to.x, c.to.y);
            },
            [&](const LineTo &c) {
                qPath.lineTo(c.to.x, c.to.y);
            },
            [&](const ConicTo &c) {
                qPath.quadTo(c.control.x, c.control.y, c.to.x, c.to.y);
            },
            [&](const CubicTo &c) {
                qPath.cubicTo(c.control1.x, c.control1.y, c.control2.x, c.control2.y, c.to.x, c.to.y);
            },
        }, cmd);
    }

    qPath.closeSubpath();
    qPathCaches[glyph.codepoint] = qPath;

    return qPath;
}
