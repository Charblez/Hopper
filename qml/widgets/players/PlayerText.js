//---------------------------------------------------------------------------
// Filename: PlayerText.js
// Author: Charles Bassani
// Description: Wording for when and how long someone played
//---------------------------------------------------------------------------
.pragma library

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//Dates arrive as undefined or invalid when nothing is known
function isDate(value)
{
    return value instanceof Date && !isNaN(value.getTime())
}

function _count(amount, singular, plural)
{
    return amount === 1 ? "1 " + singular : amount + " " + plural
}

function duration(seconds)
{
    const minutes = Math.floor(Math.max(0, seconds) / 60)
    if(minutes < 1) return "Under a minute"
    if(minutes < 60) return _count(minutes, "minute", "minutes")

    const hours = Math.floor(minutes / 60)
    const rest = minutes % 60
    return rest === 0 || hours >= 100 ? hours + " h" : hours + " h " + rest + " min"
}

function ago(date, now)
{
    if(!isDate(date)) return "Unknown"
    const minutes = Math.floor((now.getTime() - date.getTime()) / 60000)
    if(minutes < 1) return "just now"
    if(minutes < 60) return _count(minutes, "minute", "minutes") + " ago"
    if(minutes < 24 * 60) return _count(Math.floor(minutes / 60), "hour", "hours") + " ago"

    const days = Math.floor(minutes / (24 * 60))
    if(days < 30) return _count(days, "day", "days") + " ago"
    return day(date)
}

function day(date)
{
    return isDate(date) ? date.toLocaleDateString(Qt.locale(), "MMM d, yyyy") : "Unknown"
}

//Counts the running session, which is only added to the total when it ends
function playedSeconds(player, now)
{
    const total = player.playSeconds || 0
    if(!player.online || !isDate(player.sessionStart)) return total
    return total + Math.max(0, (now.getTime() - player.sessionStart.getTime()) / 1000)
}
