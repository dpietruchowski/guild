#include "richtext.h"

#include <QColor>
#include <QList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>

static const QColor CODE_BACKGROUND(128, 138, 160, 32);
static const QColor TABLE_BORDER(128, 138, 160, 96);
static const QColor LINK_COLOR(QStringLiteral("#4a7be0"));
static constexpr qreal BLOCK_MARGIN = 8;
static constexpr qreal CELL_PADDING = 6;

static void replaceImagesWithTheirAddresses(QTextDocument& document)
{
    struct Image
    {
        int position;
        int length;
        QString address;
    };
    QList<Image> images;

    for (QTextBlock block = document.begin(); block.isValid(); block = block.next())
    {
        for (auto it = block.begin(); !it.atEnd(); ++it)
        {
            const QTextFragment fragment = it.fragment();
            if (fragment.charFormat().isImageFormat())
            {
                images.prepend({ fragment.position(), fragment.length(),
                                 fragment.charFormat().toImageFormat().name() });
            }
        }
    }

    for (const Image& image : images)
    {
        QTextCursor cursor(&document);
        cursor.setPosition(image.position);
        cursor.setPosition(image.position + image.length, QTextCursor::KeepAnchor);
        cursor.insertText(image.address, QTextCharFormat());
    }
}

static bool isCode(const QTextBlock& block)
{
    const QTextBlockFormat format = block.blockFormat();
    return format.hasProperty(QTextFormat::BlockCodeFence)
        || format.hasProperty(QTextFormat::BlockCodeLanguage) || format.nonBreakableLines();
}

static void styleLinks(QTextDocument& document)
{
    QTextCharFormat link;
    link.setForeground(LINK_COLOR);

    for (QTextBlock block = document.begin(); block.isValid(); block = block.next())
    {
        for (const QTextLayout::FormatRange& range : block.textFormats())
        {
            if (range.format.isAnchor())
            {
                QTextCursor cursor(block);
                cursor.setPosition(block.position() + range.start);
                cursor.setPosition(block.position() + range.start + range.length,
                                   QTextCursor::KeepAnchor);
                cursor.mergeCharFormat(link);
            }
        }
    }
}

static void styleTables(QTextDocument& document)
{
    for (QTextFrame* frame : document.rootFrame()->childFrames())
    {
        auto* table = qobject_cast<QTextTable*>(frame);
        if (!table)
        {
            continue;
        }

        QTextTableFormat format = table->format();
        format.setBorder(1);
        format.setBorderBrush(TABLE_BORDER);
        format.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
        format.setBorderCollapse(true);
        format.setCellSpacing(0);
        format.setCellPadding(CELL_PADDING);
        format.setTopMargin(BLOCK_MARGIN);
        format.setBottomMargin(BLOCK_MARGIN);
        table->setFormat(format);

        QTextCharFormat header;
        header.setFontWeight(QFont::Bold);
        for (int column = 0; column < table->columns(); ++column)
        {
            const QTextTableCell cell = table->cellAt(0, column);
            QTextCursor cursor = cell.firstCursorPosition();
            cursor.setPosition(cell.lastCursorPosition().position(), QTextCursor::KeepAnchor);
            cursor.mergeCharFormat(header);
        }
    }
}

static void styleBlocks(QTextDocument& document)
{
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next())
    {
        QTextCursor cursor(block);
        const QTextBlockFormat format = block.blockFormat();

        if (format.headingLevel() > 0)
        {
            QTextCharFormat heading;
            heading.setProperty(QTextFormat::FontSizeAdjustment, 0);
            heading.setFontWeight(QFont::Bold);
            cursor.select(QTextCursor::BlockUnderCursor);
            cursor.mergeCharFormat(heading);
        }
        else if (isCode(block))
        {
            QTextBlockFormat code;
            code.setBackground(CODE_BACKGROUND);
            code.setTopMargin(isCode(block.previous()) ? 0 : BLOCK_MARGIN);
            code.setBottomMargin(isCode(block.next()) ? 0 : BLOCK_MARGIN);
            cursor.mergeBlockFormat(code);
        }
    }
}

static QString bodyOf(const QString& html)
{
    const qsizetype open = html.indexOf(QStringLiteral("<body"));
    const qsizetype begin = html.indexOf(QLatin1Char('>'), open) + 1;
    const qsizetype end = html.lastIndexOf(QStringLiteral("</body>"));
    return open < 0 || end < begin ? html : html.mid(begin, end - begin).trimmed();
}

QString plainToRichText(const QString& text)
{
    return QStringLiteral("<p style=\"margin:0; white-space:pre-wrap;\">")
        + text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br/>"))
        + QStringLiteral("</p>");
}

QString markdownToRichText(const QString& markdown)
{
    QTextDocument document;
    document.setMarkdown(markdown,
                         QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub)
                             | QTextDocument::MarkdownNoHTML);
    replaceImagesWithTheirAddresses(document);
    styleLinks(document);
    styleBlocks(document);
    styleTables(document);
    return bodyOf(document.toHtml());
}
