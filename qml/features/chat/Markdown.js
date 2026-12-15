// render a safe subset of markdown for Qt's rich text engine
function escapeHtml(text) {
    return String(text).replace(/&/g, "&amp;").replace(/</g, "&lt;")
        .replace(/>/g, "&gt;").replace(/"/g, "&quot;").replace(/'/g, "&#39;");
}

function safeUrl(url) {
    return /^https?:\/\/[^\s<>"']+$/i.test(url);
}

function inline(text, colors, depth) {
    if (depth > 4) return escapeHtml(text);
    var result = "", i = 0;
    while (i < text.length) {
        var rest = text.slice(i), match;
        if ((match = /^\\([\\`*_[\]{}()#+.!>~-])/.exec(rest))) {
            result += escapeHtml(match[1]);
        } else if ((match = /^`([^`\n]+)`/.exec(rest))) {
            result += '<span style="font-family:monospace; background-color:' + colors.code + '">'
                + escapeHtml(match[1]) + '</span>';
        } else if ((match = /^\[([^\]\n]+)\]\((https?:\/\/[^\s()]+)\)/i.exec(rest)) && safeUrl(match[2])) {
            result += '<a style="color:' + colors.link + '" href="' + escapeHtml(match[2]) + '">'
                + inline(match[1], colors, depth + 1) + '</a>';
        } else if ((match = /^(\*\*|__)(\S(?:[\s\S]*?\S)?)\1/.exec(rest))) {
            result += '<b>' + inline(match[2], colors, depth + 1) + '</b>';
        } else if ((match = /^(\*|_)(\S(?:[^\n]*?\S)?)\1/.exec(rest))
                   && !(i > 0 && /[\wА-Яа-я]/.test(text.charAt(i - 1)))) {
            result += '<i>' + inline(match[2], colors, depth + 1) + '</i>';
        } else {
            var plain = /^[^\\`*_\[]+/.exec(rest);
            if (plain) {
                result += escapeHtml(plain[0]);
                i += plain[0].length;
            } else {
                result += escapeHtml(text.charAt(i++));
            }
            continue;
        }
        i += match[0].length;
    }
    return result;
}

function tableCells(line) {
    return line.trim().replace(/^\||\|$/g, "").split("|").map(function(cell) { return cell.trim(); });
}

function render(text, colors) {
    var lines = String(text || "").replace(/\r\n?/g, "\n").split("\n");
    var out = [], paragraph = [], list = "", fence = "", code = [];
    function flushParagraph() {
        if (paragraph.length) {
            out.push('<p style="margin:0 0 8px 0">' + paragraph.map(function(line) {
                return inline(line, colors, 0);
            }).join("<br/>") + '</p>');
            paragraph = [];
        }
    }
    function closeList() {
        if (list) { out.push("</" + list + ">"); list = ""; }
    }
    function flushCode() {
        out.push('<table width="100%" cellspacing="0" cellpadding="8"><tr><td bgcolor="' + colors.code
            + '"><pre style="font-family:monospace; margin:0">' + escapeHtml(code.join("\n"))
            + '</pre></td></tr></table>');
        code = [];
    }
    for (var i = 0; i < lines.length; ++i) {
        var line = lines[i], match = /^\s*(```+|~~~+)/.exec(line);
        if (fence) {
            if (match && match[1].charAt(0) === fence.charAt(0) && match[1].length >= fence.length) {
                flushCode(); fence = "";
            } else code.push(line);
            continue;
        }
        if (match) {
            flushParagraph(); closeList(); fence = match[1]; continue;
        }
        if (!line.trim()) { flushParagraph(); closeList(); continue; }
        if ((match = /^\s{0,3}(#{1,6})\s+(.+?)\s*#*\s*$/.exec(line))) {
            flushParagraph(); closeList();
            var size = [1.35, 1.22, 1.12, 1.05, 1, 1][match[1].length - 1];
            out.push('<p style="margin:8px 0 4px 0"><b><span style="font-size:' + size
                + 'em">' + inline(match[2], colors, 0) + '</span></b></p>');
            continue;
        }
        if ((match = /^\s*(?:([-+*])|(\d+)[.)])\s+(.+)$/.exec(line))) {
            flushParagraph();
            var type = match[2] ? "ol" : "ul";
            if (list !== type) {
                closeList(); list = type; out.push("<" + type + ">");
            }
            out.push("<li>" + inline(match[3], colors, 0) + "</li>");
            continue;
        }
        closeList();
        if ((match = /^\s*>\s?(.*)$/.exec(line))) {
            flushParagraph();
            out.push('<p style="margin:4px 0 8px 12px; color:' + colors.quote + '"><i>'
                + inline(match[1], colors, 0) + '</i></p>');
            continue;
        }
        if (/^\s*(?:---+|\*\*\*+|___+)\s*$/.test(line)) {
            flushParagraph(); out.push("<hr/>"); continue;
        }
        if (line.indexOf("|") >= 0 && i + 1 < lines.length
                && /^\s*\|?\s*:?-{3,}:?\s*(?:\|\s*:?-{3,}:?\s*)+\|?\s*$/.test(lines[i + 1])) {
            flushParagraph();
            var rows = [tableCells(line)];
            ++i;
            while (i + 1 < lines.length && lines[i + 1].indexOf("|") >= 0 && lines[i + 1].trim())
                rows.push(tableCells(lines[++i]));
            out.push('<table width="100%" cellspacing="0" cellpadding="4" border="1">');
            rows.forEach(function(row, index) {
                out.push("<tr>");
                row.forEach(function(cell) {
                    var tag = index === 0 ? "th" : "td";
                    out.push("<" + tag + ">" + inline(cell, colors, 0) + "</" + tag + ">");
                });
                out.push("</tr>");
            });
            out.push("</table>");
            continue;
        }
        paragraph.push(line);
    }
    flushParagraph(); closeList();
    if (fence) flushCode();
    return out.join("");
}

function splitBlocks(text) {
    var lines = String(text || "").replace(/\r\n?/g, "\n").split("\n");
    var blocks = [], buffer = [], fence = "";
    function flushText() {
        while (buffer.length && !buffer[0].trim()) buffer.shift();
        while (buffer.length && !buffer[buffer.length - 1].trim()) buffer.pop();
        if (buffer.length) blocks.push({ kind: "text", text: buffer.join("\n") });
        buffer = [];
    }
    for (var i = 0; i < lines.length; ++i) {
        var line = lines[i];
        var match = /^ {0,3}(`{3,}|~{3,})(.*)$/.exec(line);
        if (fence) {
            if (match && match[1].charAt(0) === fence.charAt(0)
                    && match[1].length >= fence.length && !match[2].trim()) {
                blocks.push({ kind: "code", text: buffer.join("\n") });
                buffer = [];
                fence = "";
            } else buffer.push(line);
        } else if (match) {
            flushText();
            fence = match[1];
        } else buffer.push(line);
    }
    if (fence) blocks.push({ kind: "code", text: buffer.join("\n") });
    else flushText();
    return blocks;
}

if (typeof module !== "undefined" && module.exports)
    module.exports = { splitBlocks: splitBlocks, render: render, escapeHtml: escapeHtml, safeUrl: safeUrl };
