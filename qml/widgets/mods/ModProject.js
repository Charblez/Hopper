//---------------------------------------------------------------------------
// Filename: ModProject.js
// Author: Charles Bassani
// Description: Links and labels of Modrinth and CurseForge projects
//---------------------------------------------------------------------------
.pragma library

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
function isWebUrl(url)
{
    return /^https?:\/\//i.test(String(url || "").trim())
}

//Links come from project pages and metadata files, so anything that could
//start a program or open a network share is refused
function isLink(url)
{
    return isWebUrl(url) || /^mailto:/i.test(String(url || "").trim())
}

function openUrl(url)
{
    const target = String(url || "").trim()
    if(!isLink(target))
    {
        console.warn("Refused to open a link that is not a web address:", target)
        return
    }

    Qt.openUrlExternally(target)
}

//Project page on its source; installed CurseForge files may lack a URL.
//modrinthType is "mod" or "plugin"
function pageUrl(project, modrinthType)
{
    const info = project || {}
    if(info.websiteUrl && String(info.websiteUrl).length > 0) return String(info.websiteUrl)

    const projectId = String(info.projectId || "").trim()
    if(info.source === "curseforge")
        return projectId.length > 0 ? "https://www.curseforge.com/projects/" + encodeURIComponent(projectId) : ""

    const key = String(info.slug || info.projectId || "").trim()
    return key.length > 0 ? "https://modrinth.com/" + modrinthType + "/" + encodeURIComponent(key) : ""
}

function sourceLabel(source)
{
    return source === "curseforge" ? "CurseForge" : "Modrinth"
}

function formatDownloads(count)
{
    if(count >= 1000000) return (count / 1000000).toFixed(1) + "M"
    if(count >= 1000) return (count / 1000).toFixed(1) + "K"
    return Math.floor(Math.max(0, count)).toString()
}
