#pragma once

namespace oomi {
const char kAppShellCss[] PROGMEM = R"CSS(
body.oomi-app{margin:0;background:#e8f0f5;color:#133345;font:1rem/1.5 system-ui,sans-serif}
.oomi-app>.app-shell{width:min(760px,100%);margin:auto;padding:0 clamp(16px,5vw,32px) 24px}
.oomi-app .app-title{font-size:clamp(30px,7vw,44px);line-height:1.06;letter-spacing:-.045em}
.oomi-app button{min-height:44px;border:1px solid #a6bdca;border-radius:9px;padding:8px 13px;background:#f8fcfd;color:#133345;font:inherit;font-weight:650;cursor:pointer}
.oomi-app button.primary,.oomi-app button.active,.oomi-app button[aria-pressed=true]{background:#133345;color:white;border-color:#133345}
.oomi-app button:disabled{opacity:.58;cursor:default}
.oomi-app button[aria-busy=true]::before{content:"";display:inline-block;width:.75em;height:.75em;margin-right:.45em;border:2px solid currentColor;border-right-color:transparent;border-radius:50%;vertical-align:-.08em;animation:oomi-spin .75s linear infinite}
.oomi-progress{display:block;width:100%;height:6px;margin:10px 0 14px;accent-color:#196d68}
.oomi-app [hidden]{display:none!important}
@keyframes oomi-spin{to{transform:rotate(1turn)}}
@media(prefers-reduced-motion:reduce){.oomi-app button[aria-busy=true]::before{animation:none}.oomi-progress:not([value]){visibility:hidden}}
.oomi-app :focus-visible{outline:3px solid #196d68;outline-offset:3px}
.app-header{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:0 12px;margin:0;padding:10px 0;border-bottom:1px solid #a6bdca;color:#133345;font:1rem/1.4 system-ui,sans-serif}
.app-header .brand,.app-header nav a{display:inline-flex;min-height:44px;align-items:center;color:inherit;text-decoration:none}
.app-header .brand{gap:8px;font-size:1.15rem;font-weight:750}
.app-header nav{display:flex;gap:2px;flex-wrap:wrap}
.app-header nav a{padding:0 9px;border-radius:8px;font-size:.88rem}
.app-header nav a[aria-current=page]{background:#d4e4ed;font-weight:700}
.app-header a:focus-visible,.app-footer a:focus-visible{outline:3px solid #196d68;outline-offset:3px}
.app-footer{display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;color:#435e6e;font-size:.85rem;padding:0 0 20px}
.app-footer a{display:inline-flex;min-height:44px;align-items:center;color:#133345;text-underline-offset:4px}
)CSS";
}
