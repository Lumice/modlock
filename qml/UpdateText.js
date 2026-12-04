.pragma library

// Wording for update state. Times are Unix seconds; `now` is passed in so callers decide when to refresh.

// "just now", "5 minutes ago", "2 hours ago", "yesterday", "4 days ago", "3 months ago".
function age(then, now) {
    const seconds = Math.max(0, Number(now) - Number(then))
    if (seconds < 60) return qsTr("just now")
    const minutes = Math.floor(seconds / 60)
    if (minutes < 60) return minutes === 1 ? qsTr("1 minute ago") : qsTr("%1 minutes ago").arg(minutes)
    const hours = Math.floor(minutes / 60)
    if (hours < 24) return hours === 1 ? qsTr("1 hour ago") : qsTr("%1 hours ago").arg(hours)
    const days = Math.floor(hours / 24)
    if (days < 2) return qsTr("yesterday")
    if (days < 30) return qsTr("%1 days ago").arg(days)
    const months = Math.floor(days / 30)
    if (months < 12) return months === 1 ? qsTr("1 month ago") : qsTr("%1 months ago").arg(months)
    const years = Math.floor(days / 365)
    return years <= 1 ? qsTr("1 year ago") : qsTr("%1 years ago").arg(years)
}

// A check time the model has actually recorded (it is empty until the first check finishes).
function known(lastCheck) {
    return lastCheck !== undefined && lastCheck !== null && lastCheck !== "" && Number(lastCheck) > 0
}

// "Checked 2 hours ago", or "" when no check has finished yet.
function checkedLabel(lastCheck, now) {
    return known(lastCheck) ? qsTr("Checked %1").arg(age(lastCheck, now)) : ""
}

// The number on the Updates chip: only when a check has finished and found something.
// -1 hides it, so an unknown state and "none" both show a plain chip.
function chipCount(lastCheck, updateCount) {
    return known(lastCheck) && Number(updateCount) > 0 ? Number(updateCount) : -1
}

// True when the page was updated after the copy in the library was added. `addedAt` is the library's
// ISO date string; `updatedAt` is Unix seconds from the cached catalog page.
function newerUpload(updatedAt, addedAt) {
    const updated = Number(updatedAt)
    const added = Date.parse(addedAt) / 1000
    return updated > 0 && isFinite(added) && added > 0 && updated > added
}
