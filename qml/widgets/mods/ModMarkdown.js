//---------------------------------------------------------------------------
// Filename: ModMarkdown.js
// Author: Charles Bassani
// Description: Splits a Modrinth page's Markdown into HTML blocks. HTML in the
//              page is kept, so the result has to go through ModHtml.clean
//---------------------------------------------------------------------------
.pragma library
.import "ModMarkdownInline.js" as Inline

//---------------------------------------------------------------------------
// Constants
//---------------------------------------------------------------------------
//Quotes and lists nested deeper than this are shown as plain paragraphs
const MAX_DEPTH = 8

const FENCE = /^ {0,3}(`{3,}|~{3,})/
const HEADING = /^ {0,3}(#{1,6})(?:\s+(.*?))?(?:\s+#+)?\s*$/
const UNDERLINE = /^ {0,3}(=+|-+)\s*$/
const RULE = /^ {0,3}(?:(?:- *){3,}|(?:\* *){3,}|(?:_ *){3,})$/
const QUOTE = /^ {0,3}> ?/
const LIST_ITEM = /^( *)([-+*]|\d{1,9}[.)])(?: +(.*))?$/
const TABLE_DIVIDER = /^ {0,3}\|?\s*:?-+:?\s*(?:\|\s*:?-+:?\s*)*\|?\s*$/
const DEFINITION = /^ {0,3}\[([^\]]+)\]:\s*<?([^\s>]+)>?/
const HTML_BLOCK = /^ {0,3}(?:<!--|<\/?(?:address|blockquote|center|dd|details|div|dl|dt|h[1-6]|hr|iframe|li|ol|p|pre|script|section|style|summary|table|tbody|td|tfoot|th|thead|tr|ul)(?:[\s\/>]|$))/i

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
function toHtml(value)
{
    const lines = String(value || "").replace(/\r\n?/g, "\n").replace(/\t/g, "    ").split("\n")
    const links = {}
    return blocksToHtml(takeDefinitions(lines, links), links, 0)
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
//Removes "[name]: address" lines and collects them in links
function takeDefinitions(lines, links)
{
    let inCode = false
    return lines.filter(function(line)
    {
        if(FENCE.test(line)) inCode = !inCode
        const definition = inCode ? null : DEFINITION.exec(line)
        if(definition) links[Inline.linkKey(definition[1])] = definition[2]
        return !definition
    })
}

function isBlank(line)
{
    return line.trim().length === 0
}

function indentOf(line)
{
    return line.search(/\S|$/)
}

function isTableStart(lines, at)
{
    return lines[at].indexOf("|") >= 0 && at + 1 < lines.length
           && lines[at + 1].indexOf("|") >= 0 && TABLE_DIVIDER.test(lines[at + 1])
}

//Whether this line ends the paragraph above it
function startsBlock(lines, at)
{
    const line = lines[at]
    const item = LIST_ITEM.exec(line)
    return FENCE.test(line) || HEADING.test(line) || RULE.test(line) || QUOTE.test(line)
           || HTML_BLOCK.test(line) || isTableStart(lines, at)
           || (item !== null && !!item[3] && (!/\d/.test(item[2]) || parseInt(item[2]) === 1))
}

function blocksToHtml(lines, links, depth)
{
    const html = []
    let at = 0
    while(at < lines.length)
    {
        const line = lines[at]
        let block = null

        if(isBlank(line)) { at += 1; continue }
        else if(FENCE.test(line)) block = readFence(lines, at)
        else if(HEADING.test(line)) block = readHeading(lines, at, links)
        else if(RULE.test(line)) block = { html: "<hr>", next: at + 1 }
        else if(HTML_BLOCK.test(line)) block = readHtml(lines, at)
        else if(depth < MAX_DEPTH && QUOTE.test(line)) block = readQuote(lines, at, links, depth)
        else if(depth < MAX_DEPTH && LIST_ITEM.test(line)) block = readList(lines, at, links, depth)
        else if(isTableStart(lines, at)) block = readTable(lines, at, links)
        else if(indentOf(line) >= 4) block = readIndentedCode(lines, at)
        else block = readParagraph(lines, at, links)

        html.push(block.html)
        at = block.next
    }
    return html.join("\n")
}

function codeBlock(lines)
{
    return "<pre>" + Inline.escapeHtml(lines.join("\n")) + "</pre>"
}

function readFence(lines, at)
{
    const mark = FENCE.exec(lines[at])[1]
    const code = []
    let next = at + 1
    for(; next < lines.length; ++next)
    {
        const line = lines[next].trim()
        if(line.length >= mark.length && line === mark[0].repeat(line.length)) break
        code.push(lines[next])
    }
    return { html: codeBlock(code), next: next + 1 }
}

function readIndentedCode(lines, at)
{
    const code = []
    let next = at
    for(; next < lines.length && (isBlank(lines[next]) || indentOf(lines[next]) >= 4); ++next)
        code.push(lines[next].slice(4))
    return { html: codeBlock([code.join("\n").replace(/\s+$/, "")]), next: next }
}

function heading(level, text, links)
{
    return "<h" + level + ">" + Inline.toHtml(text, links) + "</h" + level + ">"
}

function readHeading(lines, at, links)
{
    const parts = HEADING.exec(lines[at])
    return { html: heading(parts[1].length, parts[2] || "", links), next: at + 1 }
}

//HTML runs up to the next blank line, where Markdown takes over again
function readHtml(lines, at)
{
    let next = at
    while(next < lines.length && !isBlank(lines[next])) next += 1
    return { html: lines.slice(at, next).join("\n"), next: next }
}

function readQuote(lines, at, links, depth)
{
    const inner = []
    let next = at
    for(; next < lines.length && !isBlank(lines[next]); ++next)
    {
        if(!QUOTE.test(lines[next]) && startsBlock(lines, next)) break
        inner.push(lines[next].replace(QUOTE, ""))
    }
    return { html: "<blockquote>" + blocksToHtml(inner, links, depth + 1) + "</blockquote>", next: next }
}

function readList(lines, at, links, depth)
{
    const first = LIST_ITEM.exec(lines[at])
    const base = first[1].length
    const ordered = /\d/.test(first[2])
    const items = []
    let contentIndent = 0
    let next = at

    for(; next < lines.length; ++next)
    {
        const line = lines[next]
        const afterBlank = next > at && isBlank(lines[next - 1])
        const item = LIST_ITEM.exec(line)

        if(isBlank(line)) items[items.length - 1].push("")
        else if(next > at && indentOf(line) >= contentIndent) items[items.length - 1].push(line.slice(contentIndent))
        else if(item && !RULE.test(line) && ordered === /\d/.test(item[2]) && (next === at || item[1].length >= base))
        {
            contentIndent = item[1].length + item[2].length + 1
            items.push([item[3] || ""])
        }
        else if(item || afterBlank || startsBlock(lines, next)) break
        else items[items.length - 1].push(line.trim())
    }

    const tag = ordered ? "ol" : "ul"
    const start = ordered && parseInt(first[2]) !== 1 ? " start=\"" + parseInt(first[2]) + "\"" : ""
    const html = items.map(function(itemLines)
    {
        itemLines[0] = itemLines[0].replace(/^\[ \] /, "\u2610 ").replace(/^\[x\] /i, "\u2611 ")

        //The text sits next to its bullet, not in a paragraph below it
        return "<li>" + blocksToHtml(itemLines, links, depth + 1).replace(/^<p>([\s\S]*?)<\/p>/, "$1") + "</li>"
    })
    return { html: "<" + tag + start + ">" + html.join("") + "</" + tag + ">", next: next }
}

function tableCells(line)
{
    //An escaped bar belongs to the text, so it waits as a private-use character
    return line.trim().replace(/^\|/, "").replace(/\\\|/g, "\uE002").replace(/\|$/, "").split("|")
               .map(function(cell) { return cell.replace(/\uE002/g, "|").trim() })
}

function readTable(lines, at, links)
{
    const columns = tableCells(lines[at]).length
    const aligns = tableCells(lines[at + 1]).map(function(cell)
    {
        if(/^:.*:$/.test(cell)) return " align=\"center\""
        return /:$/.test(cell) ? " align=\"right\"" : ""
    })

    function row(line, tag)
    {
        const cells = tableCells(line)
        let html = ""
        for(let i = 0; i < columns; ++i)
            html += "<" + tag + (aligns[i] || "") + ">" + Inline.toHtml(cells[i] || "", links) + "</" + tag + ">"
        return "<tr>" + html + "</tr>"
    }

    let html = row(lines[at], "th")
    let next = at + 2
    for(; next < lines.length && lines[next].indexOf("|") >= 0; ++next) html += row(lines[next], "td")
    return { html: "<table>" + html + "</table>", next: next }
}

function readParagraph(lines, at, links)
{
    const text = [lines[at].trim()]
    let next = at + 1
    for(; next < lines.length && !isBlank(lines[next]); ++next)
    {
        const underline = UNDERLINE.exec(lines[next])
        if(underline)
            return { html: heading(underline[1][0] === "=" ? 1 : 2, text.join("\n"), links), next: next + 1 }
        if(startsBlock(lines, next)) break

        //Two spaces at the end of a line are a line break
        text[text.length - 1] += / {2,}$/.test(lines[next - 1]) ? "\\" : ""
        text.push(lines[next].trim())
    }
    return { html: "<p>" + Inline.toHtml(text.join("\n"), links) + "</p>", next: next }
}
