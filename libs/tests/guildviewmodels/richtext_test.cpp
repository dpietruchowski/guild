#include <gtest/gtest.h>

#include "guildviewmodels/richtext.h"
#include "qtprinters.h"

TEST(RichTextTest, PlainText_KeepsItsLinesAndSymbols)
{
    const QString html = plainToRichText(QStringLiteral("a <b>\n**c**"));

    EXPECT_TRUE(html.contains(QStringLiteral("a &lt;b&gt;<br/>**c**")));
}

TEST(RichTextTest, Markdown_IsFormatted)
{
    const QString html = markdownToRichText(QStringLiteral("**bold** and `code`"));

    EXPECT_FALSE(html.contains(QStringLiteral("**")));
    EXPECT_TRUE(html.contains(QStringLiteral("font-weight")));
    EXPECT_FALSE(html.contains(QStringLiteral("<body")));
}

TEST(RichTextTest, Markdown_ShowsTagsAsText)
{
    const QString html
        = markdownToRichText(QStringLiteral("use QList<int> and <img src=\"x.png\">"));

    EXPECT_TRUE(html.contains(QStringLiteral("QList&lt;int&gt;")));
    EXPECT_FALSE(html.contains(QStringLiteral("<img")));
}

TEST(RichTextTest, Markdown_NamesImagesInsteadOfLoadingThem)
{
    const QString html = markdownToRichText(
        QStringLiteral("look ![a](https://example.com/a.png) here ![b](b.png)"));

    EXPECT_FALSE(html.contains(QStringLiteral("<img")));
    EXPECT_TRUE(html.contains(QStringLiteral("https://example.com/a.png")));
    EXPECT_TRUE(html.contains(QStringLiteral("b.png")));
}

TEST(RichTextTest, Tables_HaveABoldHeader)
{
    const QString html = markdownToRichText(QStringLiteral("| a | b |\n|---|---|\n| c | d |\n"));

    EXPECT_EQ(html.count(QStringLiteral("font-weight")), 2);
    EXPECT_TRUE(html.contains(QStringLiteral("cellpadding=\"6\"")));
}
