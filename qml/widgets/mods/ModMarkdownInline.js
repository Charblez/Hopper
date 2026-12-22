//---------------------------------------------------------------------------
// Filename: ModMarkdownInline.js
// Author: Charles Bassani
// Description: Markdown inside a paragraph: links, images, code and emphasis.
//              Lengths are capped so a hostile page can't stall the app
//---------------------------------------------------------------------------
.pragma library

//---------------------------------------------------------------------------
// Constants
//---------------------------------------------------------------------------
const WEB_ADDRESS = /\bhttps?:\/\/[^\s<>\uE000\uE001]{1,2000}/gi

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
function escapeHtml(value)
{
    return String(value || "")
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")
        .replace(/"/g, "&quot;")
}

//Names of "[name]: address" links ignore case and spacing
function linkKey(name)
{
    return "=" + String(name).trim().toLowerCase().replace(/\s+/g, " ")
}

//links holds the page's "[name]: address" lines by linkKey
function toHtml(value, links)
{
    //Finished parts wait as private-use placeholders, so later rules leave
    //them alone
    const done = []
    function hold(html)
    {
        done.push(html)
        return "\uE000" + (done.length - 1) + "\uE001"
    }
    function release(text)
    {
        return text.replace(/\uE000(\d+)\uE001/g, function(match, index) { return done[Number(index)] })
    }
    function holdAddress(address)
    {
        const end = /[.,;:!?'"*_~)]*$/.exec(address)[0]
        const link = address.slice(0, address.length - end.length)
        return hold("<a href=\"" + escapeHtml(link) + "\">" + escapeHtml(link) + "</a>") + end
    }
    function image(alt, address)
    {
        return hold("<img src=\"" + escapeHtml(release(address)) + "\" alt=\""
                    + escapeHtml(alt.replace(/\uE000\d+\uE001/g, "")) + "\">")
    }
    function link(label, address)
    {
        //A label that is itself an address must not become a second link
        const text = label.replace(WEB_ADDRESS, function(match) { return hold(escapeHtml(match)) })
        return hold("<a href=\"" + escapeHtml(release(address)) + "\">") + text + hold("</a>")
    }

    let text = String(value || "").replace(/[\uE000\uE001]/g, "")

        .replace(/(`+)([^`]{1,2000})\1(?!`)/g, function(match, mark, code)
        {
            return hold("<code>" + escapeHtml(code.trim()) + "</code>")
        })
        .replace(/\\\n/g, function() { return hold("<br>") })
        .replace(/\\([!-\/:-@\[-`{-~])/g, function(match, character) { return hold(escapeHtml(character)) })
        .replace(/<(https?:\/\/[^\s<>]{1,2000})>/gi, function(match, address) { return holdAddress(address) })
        .replace(/<\/?[a-z][^<>]{0,4000}>|<!--[^<>]{0,4000}-->/gi, function(tag) { return hold(tag) })

        .replace(/!\[([^\[\]]{0,1000})\]\(\s*([^()\s]{1,4000}|[^()\s]{0,2000}\([^()\s]{0,2000}\)[^()\s]{0,2000})(?:\s+[^()]{0,1000})?\)/g,
                 function(match, alt, address) { return image(alt, address) })
        .replace(/!\[([^\[\]]{0,1000})\](?:\[([^\[\]]{0,1000})\])?/g, function(match, alt, name)
        {
            const address = links[linkKey(name || alt)]
            return address ? image(alt, address) : match
        })
        .replace(/\[([^\[\]]{1,2000})\]\(\s*([^()\s]{1,4000}|[^()\s]{0,2000}\([^()\s]{0,2000}\)[^()\s]{0,2000})(?:\s+[^()]{0,1000})?\)/g,
                 function(match, label, address) { return link(label, address) })
        .replace(/\[([^\[\]]{1,2000})\](?:\[([^\[\]]{0,1000})\])?/g, function(match, label, name)
        {
            const address = links[linkKey(name || label)]
            return address ? link(label, address) : match
        })
        .replace(WEB_ADDRESS, holdAddress)

        //Entities such as &copy; are already HTML
        .replace(/&(?!#?\w{1,31};)/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")

        .replace(/\*\*\*(?=[^\s*])([^*]{0,2000}[^\s*])\*\*\*/g, "<b><i>$1</i></b>")
        .replace(/\*\*(?=[^\s*])((?:[^*]|\*(?!\*)){0,2000}[^\s])\*\*/g, "<b>$1</b>")
        .replace(/(^|[^\w])__(?=[^\s_])((?:[^_]|_(?!_)){0,2000}[^\s_])__(?!\w)/g, "$1<b>$2</b>")
        .replace(/\*(?=[^\s*])([^*]{0,2000}[^\s*]|)\*/g, function(match, inner)
        {
            return inner.length > 0 ? "<i>" + inner + "</i>" : match
        })
        .replace(/(^|[^\w])_(?=[^\s_])([^_]{0,2000}[^\s_])_(?!\w)/g, "$1<i>$2</i>")
        .replace(/~~(?=[^\s~])([^~]{0,2000}[^\s~])~~/g, "<s>$1</s>")

    return release(release(text))
}
