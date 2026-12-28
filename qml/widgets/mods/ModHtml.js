//---------------------------------------------------------------------------
// Filename: ModHtml.js
// Author: Charles Bassani
// Description: Turns project pages, Markdown from Modrinth or HTML from
//              CurseForge, into rich text that is safe to show
//---------------------------------------------------------------------------
.pragma library
.import "ModMarkdown.js" as Markdown
.import "ModMarkdownInline.js" as Inline
.import "ModProject.js" as ModProject

//---------------------------------------------------------------------------
// Constants
//---------------------------------------------------------------------------
//Only these reach the page; the text inside any other tag stays
const TAGS = ["a", "b", "big", "blockquote", "br", "center", "code", "dd", "div", "dl", "dt", "em", "h1", "h2",
              "h3", "h4", "h5", "h6", "hr", "i", "li", "ol", "p", "pre", "s", "small", "span", "strong", "sub",
              "sup", "table", "tbody", "td", "tfoot", "th", "thead", "tr", "tt", "u", "ul"]

//Written differently in Qt's rich text
const RENAMED = { "del": "s", "ins": "u", "kbd": "code", "samp": "code", "section": "div", "strike": "s", "summary": "h4" }

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
//Images wider than imageWidth are scaled down
function fromMarkdown(value, imageWidth)
{
    return clean(Markdown.toHtml(value), imageWidth)
}

//Rebuilds every tag from the lists above, so scripts, styles, embeds and
//addresses that aren't on the web never reach the page
function clean(value, imageWidth)
{
    let roomForImage = imageWidth
    return String(value || "")
        .replace(/<(script|style|iframe)\b[\s\S]*?(?:<\/\1\s*>|$)/gi, "")
        .replace(/<!--[\s\S]*?(?:-->|$)/g, "")
        .replace(/<(\/?)([a-z][a-z0-9]*)((?:\s|\/)(?:"[^"]{0,4000}"|'[^']{0,4000}'|[^<>"']){0,4000})?>|</gi,
                 function(match, slash, name, attributes, offset, page)
        {
            if(!name) return "&lt;"

            const lower = name.toLowerCase()
            if(lower === "img") return imageHtml(attributes, roomForImage)

            if(lower === "tr" && !slash) roomForImage = cellWidth(page, offset, imageWidth)
            else if(lower === "table") roomForImage = imageWidth

            const tag = RENAMED[lower] || lower
            if(TAGS.indexOf(tag) < 0) return ""
            return slash ? "</" + tag + ">" : "<" + tag + attributesHtml(tag, attributes) + ">"
        })
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
//Images share the width of a table row, less the cells' padding
function cellWidth(page, rowStart, pageWidth)
{
    const row = page.slice(rowStart, rowStart + 20000).split(/<\/tr/i)[0]
    const cells = row.match(/<t[dh]\b/gi)
    return Math.max(16, Math.floor(pageWidth / (cells ? cells.length : 1)) - 16)
}

function unescapeHtml(value)
{
    return String(value || "")
        .replace(/&lt;/g, "<")
        .replace(/&gt;/g, ">")
        .replace(/&quot;/g, "\"")
        .replace(/&#39;/g, "'")
        .replace(/&amp;/g, "&")
}

function attribute(attributes, name)
{
    const found = new RegExp("(?:^|[\\s\"'/])" + name + "\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)'|([^\\s\"'>]+))", "i")
                      .exec(attributes || "")
    return found ? unescapeHtml(found[1] || found[2] || found[3] || "").trim() : ""
}

function attributesHtml(tag, attributes)
{
    let html = tag === "table" ? " border=\"1\" cellspacing=\"0\" cellpadding=\"6\"" : ""

    if(tag === "a")
    {
        const href = attribute(attributes, "href")
        if(ModProject.isLink(href)) html += " href=\"" + Inline.escapeHtml(href) + "\""
    }

    const styled = /text-align\s*:\s*(left|center|right)/i.exec(attribute(attributes, "style"))
    const align = (styled ? styled[1] : attribute(attributes, "align")).toLowerCase()
    if(/^(left|center|right)$/.test(align)) html += " align=\"" + align + "\""

    for(const name of ["colspan", "rowspan", "start"])
    {
        const number = attribute(attributes, name)
        if(/^\d{1,3}$/.test(number)) html += " " + name + "=\"" + number + "\""
    }
    return html
}

//Pixels of "120", "120px" or "50%"; 0 when unset
function pixels(size, whole)
{
    const parts = /^(\d{1,5})(?:\.\d+)?\s*(px|%)?$/i.exec(size)
    if(!parts) return 0
    return parts[2] === "%" ? Math.round(whole * Math.min(100, Number(parts[1])) / 100) : Number(parts[1])
}

function imageHtml(attributes, imageWidth)
{
    let source = attribute(attributes, "src")
    const alt = attribute(attributes, "alt")
    if(source.indexOf("//") === 0) source = "https:" + source

    //Other schemes would read local files or network shares
    if(!ModProject.isWebUrl(source)) return ""

    //QTextDocument may retain every decoded frame of an animated GIF. Keep
    //animation available without letting a single page use tens of MB.
    if(/\.gif(?:[?#].*)?$/i.test(source))
        return "<a href=\"" + Inline.escapeHtml(source) + "\">" + Inline.escapeHtml(qsTr("View %1").arg(alt || qsTr("animation"))) + "</a>"

    const width = pixels(attribute(attributes, "width"), imageWidth)
    const height = pixels(attribute(attributes, "height"), 0)
    let size = " style=\"max-width: " + Math.round(imageWidth) + "px;\""
    if(width > 0) size += " width=\"" + Math.min(width, Math.round(imageWidth)) + "\""
    else if(height > 0) size += " height=\"" + height + "\""

    //Qt draws an image that starts a centered line at the left edge, so a
    //tiny space goes first
    return "<span style=\"font-size: 1px; text-decoration: none;\">&nbsp;</span><img src=\"" + Inline.escapeHtml(source) + "\"" + size + " alt=\"" + Inline.escapeHtml(alt) + "\">"
}
