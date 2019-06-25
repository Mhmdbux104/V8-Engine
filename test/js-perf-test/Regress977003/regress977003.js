// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
function Regress977003() {

var lexCss;
var decodeCss;
(function() {
    function d(s) {
        var i = parseInt(s.substring(1), 16);
        if (i > 0xffff) {
            return i -= 0x10000,
            String.fromCharCode(0xd800 + (i >> 10), 0xdc00 + (i & 0x3FF));
        } else if (i == i) {
            return String.fromCharCode(i);
        } else if (s[1] < " ") {
            return "";
        } else {
            return s[1];
        }
    }
    function e(s, i) {
        return '"' + s.replace(/[\u0000-\u001f\\\"<>]/g, i) + '"';
    }
    function a(i) {
        return c[i] || (c[i] = "\\" + i.charCodeAt(0).toString(16) + " ");
    }
    function b(i) {
        return f[i] || (f[i] = (i < "\x10" ? "%0" : "%") + i.charCodeAt(0).toString(16));
    }
    var c = {
        "\\": "\\\\"
    };
    var f = {
        "\\": "%5c"
    };
    var g = "[\\t\\n\\f ]";
    var W = g + "*";
    var N = "[\\n\\f]";
    var h = "[\\ud800-\\udbff][\\udc00-\\udfff]";
    var k = "[\\u0080-\\ud7ff\\ue000-\\ufffd]|" + h;
    var U = "[0-9a-fA-F]{1,6}" + g + "?";
    var l = "\\\\" + U;
    var E = "(?:" + U + "|[\\u0020-\\u007e\\u0080-\\ud7ff\\ue000\\ufffd]|" + h + ")";
    var m = "\\\\" + E;
    var o = "(?:[\\t\\x21\\x23-\\x26\\x28-\\x5b\\x5d-\\x7e]|" + k + "|" + m + ")";
    var p = '[^\'"\\n\\f\\\\]|\\\\[\\s\\S]';
    var q = '"(?:\'|' + p + ')*"' + '|\'(?:\"|' + p + ')*\'';
    var r = "[-+]?(?:[0-9]+(?:[.][0-9]+)?|[.][0-9]+)";
    var t = "(?:[a-zA-Z_]|" + k + "|" + m + ")";
    var u = "(?:[a-zA-Z0-9_-]|" + k + "|" + m + ")";
    var v = u + "+";
    var I = "-?" + t + u + "*";
    var A = "@" + I;
    var H = "#" + v;
    var w = r;
    var x = "(?:@?-?" + t + "|#)" + u + "*";
    var P = r + "%";
    var D = r + I;
    var y = r + "(?:%|" + I + ")?";
    var z = "url[(]" + W + "(?:" + q + "|" + o + "*)" + W + "[)]";
    var B = "U[+][0-9A-F?]{1,6}(?:-[0-9A-F]{1,6})?";
    var C = "<\!--";
    var F = "-->";
    var S = g + "+";
    var G = "/(?:[*][^*]*[*]+(?:[^/][^*]*[*]+)*/|/[^\\n\\f]*)";
    var J = "(?!url[(])" + I + "[(]";
    var K = "~=";
    var L = "[|]=";
    var M = "[^]=";
    var O = "[$]=";
    var Q = "[*]=";
    var R = "[~|^$*]=";
    var T = '[^"\'\\\\/]|/(?![/*])';
    var V = "\\uFEFF";
    var X = new RegExp([V, B, z, J, x, q, y, C, F, S, G, R, T].join("|"),"gi");
    decodeCss = function(i) {
        return i.replace(new RegExp("\\\\(?:" + E + "|" + N + ")","g"), d);
    }
    ;
    lexCss = function(s) {
        s = "" + s;
        var Y = s.replace(/\r\n?/g, "\n").match(X) || [];
        var j = 0;
        var Z = " ";
        for (var i = 0, n = Y.length; i < n; ++i) {
            var $ = decodeCss(Y[i]);
            var _ = $.length;
            var cc = $.charCodeAt(0);
            $ = (cc == '"'.charCodeAt(0) || cc == '\''.charCodeAt(0)) ? e($.substring(1, _ - 1), a) : (cc == "/".charCodeAt(0) && _ > 1 || $ == "\\" || $ == F || $ == C || $ == "\ufeff" || cc <= " ".charCodeAt(0)) ? " " : /url\(/i.test($) ? "url(" + e($.replace(new RegExp("^url\\(" + W + '["\']?|["\']?' + W + "\\)$","gi"), ""), b) + ")" : $;
            if (Z != $ || $ != " ") {
                Y[j++] = Z = $;
            }
        }
        Y.length = j;
        return Y;
    }
    ;
}
)();
if (typeof window !== "undefined") {
    window["lexCss"] = lexCss;
    window["decodeCss"] = decodeCss;
}
lexCss("color:");

}

createSuite('Regress977003', 1, Regress977003, ()=>{});
