function createLametricLink() {
    const e = document.getElementById("lametric-iconID").value,
    t = document.createElement("img");
    t.onerror = function() {
        openModalMessage("错误", "<b>此ID不存在</b>")
    },
    t.src = "https://developer.lametric.com/content/apps/icon_thumbs/" + e;
    const n = document.getElementById("icon-container");
    n.innerHTML = "",
    n.appendChild(t)
}
async function downloadLametricImage() {
    const e = document.getElementById("lametric-iconID").value;
    try {
        let n = await fetch("https://developer.lametric.com/content/apps/icon_thumbs/" + e),
        o = await n.blob();
        var t = "";
        const c = n.headers.get("content-type");
        if ("image/jpeg" === c || "image/png" === c) {
            t = ".jpg";
            let n = new Image,
            c = URL.createObjectURL(o);
            n.onload = function() {
                let o = document.createElement("canvas");
                o.width = n.width,
                o.height = n.height,
                o.getContext("2d").drawImage(n, 0, 0, n.width, n.height),
                o.toBlob((function(n) {
                    sendBlob(n, e, t)
                }), "image/jpeg", 1),
                URL.revokeObjectURL(c)
            },
            n.src = c
        } else "image/gif" === n.headers.get("content-type") && sendBlob(o, e, t = ".gif")
    } catch(e) {
        console.log("错误"),
        openModalMessage("错误", "<b>此ID不存在</b>")
    }
}
function sendBlob(e, t, n) {
    const o = new FormData;
    o.append("image", e, "ICONS/" + t + n),
    fetch("/edit", {
        method: "POST",
        body: o,
        mode: "no-cors"
    }).then((e => {
        e.ok && openModalMessage("完成", "<b>图标已保存</b>")
    })).catch((e => {
        console.log(e)
    }))
}