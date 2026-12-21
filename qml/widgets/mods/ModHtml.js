//---------------------------------------------------------------------------
// Filename: ModHtml.js
// Author: Charles Bassani
// Description: Turns project pages, Markdown from Modrinth or HTML from
//              CurseForge, into rich text that is safe to show
//---------------------------------------------------------------------------
.pragma library
.import "ModProject.js" as ModProject

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
//Drops scripts and embeds and sizes images like Modrinth pages
function fromHtml(value)
{
    return String(value || "")
        .replace(/<script[\s\S]*?<\/script>/gi, "")
        .replace(/<style[\s\S]*?<\/style>/gi, "")
        .replace(/<iframe[\s\S]*?<\/iframe>/gi, "")
        .replace(/<!--[\s\S]*?-->/g, "")

        //Qt accepts tag names with spaces or entities, which the image rule
        //below would miss, so those stay plain text
        .replace(/<(?!\/?[a-z][a-z0-9]*[\s\/>])/gi, "&lt;")

        //CSS and table backgrounds load images from any scheme
        .replace(/\burl\s*\(/gi, "none(")
        .replace(/\bbackground\s*=/gi, "data-background=")

        .replace(/<img\b[^>]*(?:>|$)/gi, function(tag)
        {
            const image = parseImageTag(tag)
            return image ? imageHtml(image.source, image.alt) : ""
        })
}

//Minimal Markdown to rich text for Modrinth project pages
function fromMarkdown(value)
{
    var lines = String(value || "").replace(/\r\n/g, "\n").replace(/\r/g, "\n").split("\n")
    var html = []
    var listType = ""
    var inCodeBlock = false

    function closeList()
    {
        if(listType.length > 0)
        {
            html.push("</" + listType + ">")
            listType = ""
        }
    }

    function openList(type)
    {
        if(listType !== type)
        {
            closeList()
            html.push("<" + type + " style=\"margin: 0 0 10px 18px;\">")
            listType = type
        }
    }

    function pushParagraph(text)
    {
        var trimmed = String(text || "").trim()
        if(trimmed.length > 0)
            html.push("<p style=\"margin: 0 0 10px 0;\">" + inlineMarkdownToHtml(trimmed) + "</p>")
    }

    for(var i = 0; i < lines.length; ++i)
    {
        var line = normalizeMarkdownLine(lines[i]).replace(/\t/g, "    ")
        var trimmed = line.trim()

        if(trimmed.indexOf("```") === 0)
        {
            closeList()
            if(inCodeBlock)
                html.push("</pre>")
            else
                html.push("<pre style=\"margin: 0 0 10px 0;\">")
            inCodeBlock = !inCodeBlock
            continue
        }

        if(inCodeBlock)
        {
            html.push(escapeHtml(line) + "\n")
            continue
        }

        if(trimmed.length === 0)
        {
            closeList()
            continue
        }

        if(/^\|?\s*:?-{3,}:?\s*(\|\s*:?-{3,}:?\s*)+\|?$/.test(trimmed))
        {
            closeList()
            continue
        }

        var heading = /^(#{1,6})\s+(.+)$/.exec(trimmed)
        if(heading)
        {
            closeList()
            var level = Math.min(3, heading[1].length)
            html.push("<h" + level + " style=\"margin: 12px 0 8px 0;\">" +
                      inlineMarkdownToHtml(heading[2]) +
                      "</h" + level + ">")
            continue
        }

        var unordered = /^\s*[-+*]\s+(.+)$/.exec(line)
        if(unordered)
        {
            openList("ul")
            html.push("<li>" + inlineMarkdownToHtml(unordered[1]) + "</li>")
            continue
        }

        var ordered = /^\s*\d+[\.)]\s+(.+)$/.exec(line)
        if(ordered)
        {
            openList("ol")
            html.push("<li>" + inlineMarkdownToHtml(ordered[1]) + "</li>")
            continue
        }

        if(trimmed.indexOf("|") >= 0 && /^\|?[^|]+\|/.test(trimmed))
        {
            closeList()
            var rawCells = trimmed.replace(/^\|/, "")
                                  .replace(/\|$/, "")
                                  .split("|")
            var cellText = []
            var cellHtml = []
            for(var c = 0; c < rawCells.length; ++c)
            {
                var cell = rawCells[c].trim()
                var plain = stripMarkdownImages(cell).trim()
                if(plain.length > 0)
                    cellText.push(plain)
                if(cell.length > 0)
                    cellHtml.push(inlineMarkdownToHtml(cell))
            }

            var joined = cellText.join(" ").toLowerCase()
            if(cellHtml.length > 0 && joined !== "icon description")
                html.push("<p style=\"margin: 0 0 10px 0;\">" + cellHtml.join(" - ") + "</p>")
            continue
        }

        closeList()
        pushParagraph(trimmed)
    }

    closeList()
    if(inCodeBlock)
        html.push("</pre>")
    return html.join("")
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
function escapeHtml(value)
{
    return String(value || "")
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")
        .replace(/"/g, "&quot;")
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

//{ source, alt } of an <img> tag, or null without a source
function parseImageTag(tag)
{
    const src = /\bsrc=["']([^"']+)["']/i.exec(tag)
    const alt = /\balt=["']([^"']*)["']/i.exec(tag)
    return src ? { source: unescapeHtml(src[1]), alt: unescapeHtml(alt ? alt[1] : "") } : null
}

function imageHtml(source, alt)
{
    var src = String(source || "").trim()
    if(src.indexOf("//") === 0)
        src = "https:" + src

    // Other schemes would read local files or network shares
    if(!ModProject.isWebUrl(src))
        return ""

    // QTextDocument may retain every decoded frame of an animated GIF. Keep
    // animation available without letting a single README consume tens of MB.
    if(/\.gif(?:[?#].*)?$/i.test(src))
    {
        var label = String(alt || "Animated image").trim()
        if(label.length === 0)
            label = "Animated image"
        return "<p><a href=\"" + escapeHtml(src) + "\">View "
             + escapeHtml(label) + "</a></p>"
    }

    return "<br><img src=\"" + escapeHtml(src) + "\" width=\"720\" alt=\"" +
           escapeHtml(alt || "") + "\"><br>"
}

function stripMarkdownImages(value)
{
    return String(value || "")
        .replace(/!\[[^\]]*\]\([^)]+\)/g, "")
        .replace(/<img\b[^>]*>/gi, "")
}

function normalizeMarkdownLine(value)
{
    return String(value || "")
        .replace(/<\/?details[^>]*>/gi, "")
        .replace(/<summary[^>]*>/gi, "")
        .replace(/<\/summary>/gi, "")
        .replace(/<br\s*\/?>/gi, " ")
}

function inlineMarkdownToHtml(value)
{
    var images = []

    // Images wait as private-use placeholders while the text is escaped
    var raw = String(value || "").replace(/[\uE000\uE001]/g, "")

    raw = raw.replace(/!\[([^\]]*)\]\(([^)\s]+)(?:\s+["'][^"']*["'])?\)/g,
                      function(match, alt, src)
                      {
                          var index = images.length
                          images.push({ source: src, alt: alt })
                          return "\uE000" + index + "\uE001"
                      })
    raw = raw.replace(/<img\b[^>]*>/gi, function(tag)
                      {
                          var image = parseImageTag(tag)
                          if(!image) return tag

                          images.push(image)
                          return "\uE000" + (images.length - 1) + "\uE001"
                      })

    var text = escapeHtml(raw)

    text = text.replace(/\uE000(\d+)\uE001/g,
                        function(match, index)
                        {
                            var image = images[Number(index)]
                            return image ? imageHtml(image.source, image.alt) : ""
                        })

    text = text.replace(/\[([^\]]+)\]\(([^)\s]+)(?:\s+[^)]*)?\)/g,
                        function(match, label, url)
                        {
                            return "<a href=\"" + url + "\">" + label + "</a>"
                        })
    text = text.replace(/`([^`]+)`/g, "<span style=\"font-family: monospace;\">$1</span>")
    text = text.replace(/\*\*([^*]+?)\*\*/g, "<b>$1</b>")
    text = text.replace(/\*([^*]+)\*/g, "<i>$1</i>")
    text = text.replace(/\*\*/g, "")
    return text
}
