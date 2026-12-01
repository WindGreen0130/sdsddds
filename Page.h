#pragma once
#include <Arduino.h>
const char page[] PROGMEM = R"VIBE32(<!doctype html>
<html lang="zh-Hant">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Vibe32 · 程式對話</title>
<style>
:root{color-scheme:dark;font:16px system-ui,sans-serif;--bg:#10131a;--panel:#191e29;--line:#30384a;--text:#edf0f7;--muted:#a9b4ca;--accent:#baf681}*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);min-height:100dvh}header{position:sticky;top:0;z-index:1;background:var(--bg);border-bottom:1px solid var(--line);padding:12px clamp(14px,4vw,48px);display:flex;justify-content:space-between;align-items:center;gap:10px}strong{font-size:1.12rem}.mark{font-family:monospace;color:var(--accent);margin-right:10px}button,input,textarea{font:inherit;color:inherit}button{border:1px solid var(--line);background:var(--panel);border-radius:9px;padding:8px 12px;cursor:pointer;font-size:.875rem}button:hover{border-color:var(--accent)}button:disabled{opacity:.5;cursor:default}button.primary{background:var(--accent);color:#15220e;font-weight:700;border-color:transparent}main{margin:auto;width:min(800px,100%);padding:28px 14px 12px;min-height:60vh}#welcome{margin:9vh auto 4vh}h1{font-size:clamp(1.7rem,5vw,2.8rem);letter-spacing:-.04em;margin:0 0 10px}p{line-height:1.55;color:var(--muted)}.examples{display:flex;gap:8px;flex-wrap:wrap}.message{margin:0 0 20px;overflow-wrap:anywhere;line-height:1.6}.message>strong{font-size:.875rem;color:var(--muted)}.user{background:var(--panel);border:1px solid var(--line);padding:12px 16px;border-radius:14px;margin-left:clamp(0px,6vw,70px)}.prose{white-space:pre-wrap}.snippet{border:1px solid var(--line);background:#0b1018;border-radius:10px;margin:12px 0;overflow:hidden}.snippet header{position:static;background:var(--panel);font-size:.85rem;padding:6px 10px}.snippet pre{white-space:pre;overflow:auto;margin:0;padding:12px;font:14px/1.55 Consolas,monospace}.dock{position:sticky;bottom:0;background:var(--bg);padding:8px 14px 14px;margin:auto;width:min(800px,100%)}form{background:var(--panel);border:1px solid var(--line);border-radius:14px;padding:10px}textarea,input[type=password],input[type=text]{width:100%;border:1px solid var(--line);background:var(--bg);border-radius:8px;padding:10px}textarea{resize:vertical;min-height:80px}.actions{display:flex;align-items:center;gap:8px;margin-top:8px}.actions span{flex:1;font-size:.85rem;color:var(--muted);overflow-wrap:anywhere}dialog{background:var(--panel);color:var(--text);border:1px solid var(--line);border-radius:14px;width:min(450px,95vw);padding:18px}dialog::backdrop{background:#000a}label{display:block;margin:10px 0 6px;font-size:.9rem}a{color:var(--accent)}[hidden]{display:none!important}
</style>
<header><strong><span class="mark" aria-hidden="true">[&gt;_]</span>Vibe32</strong><div><button id="clear">新對話</button> <button id="settings">AI 設定</button></div></header>
<main>
<section id="welcome"><h1>今天想寫什麼程式？</h1><p>直接描述你想做的功能，或貼上程式碼和錯誤訊息。你可以接著提問，讓 AI 依照前面的對話繼續修改。</p>
<div class="examples"><button type="button">用 Python 寫一個整理下載資料夾的工具</button><button type="button">幫我除錯這段程式碼</button><button type="button">寫一個 ESP32 的 LED 閃爍範例</button></div></section>
<section id="chat" aria-label="對話記錄"></section>
</main>
<div class="dock"><form id="composer">
<textarea id="prompt" aria-label="程式需求" placeholder="描述需求、貼上程式碼或錯誤訊息…" required></textarea>
<div class="actions"><span id="status" role="status"></span><button type="button" id="stop" hidden>停止</button><button class="primary" id="send">送出</button></div>
</form></div>
<dialog id="config">
<h2>AI 設定</h2><form id="credentials"><label for="key">OpenAI API 金鑰</label><input id="key" type="password" autocomplete="off" spellcheck="false" placeholder="sk-…">

<label for="model">模型</label><input id="model" type="text" value="gpt-5-mini" spellcheck="false">
<p>金鑰只保留到 USB 橋接程式關閉。<a href="https://platform.openai.com/api-keys" target="_blank" rel="noopener noreferrer">取得金鑰</a></p>
<p id="config-status" role="status"></p><button class="primary" id="save-settings">儲存</button> <button type="button" id="done">關閉</button></form>
</dialog>
<script>
'use strict';
const el = id => document.getElementById(id);
const chat = el('chat');
const prompt = el('prompt');
const status = el('status');
const storageKey = 'vibe32-chat-v1';
let messages = [];
let pending;
try {
  const saved = JSON.parse(localStorage.getItem(storageKey));
  if (Array.isArray(saved)) messages = saved.filter(m => m && ['user','assistant'].includes(m.role) && typeof m.content === 'string');
} catch {}
function save() {
  try { localStorage.setItem(storageKey, JSON.stringify(messages)); }
  catch { status.textContent = '無法儲存這次對話。'; }
}
function node(tag, text, className) {
  const element = document.createElement(tag);
  element.textContent = text;
  if (className) element.className = className;
  return element;
}
function snippet(language, source) {
  const box = node('div', '', 'snippet');
  const bar = node('header', language || '程式碼');
  const copy = node('button', '複製');
  copy.addEventListener('click', async () => {
    try { await navigator.clipboard.writeText(source); }
    catch {
      const range = document.createRange();
      range.selectNodeContents(code);
      window.getSelection().removeAllRanges();
      window.getSelection().addRange(range);
      copy.textContent = '已選取';
      return;
    }
    copy.textContent = '已複製';
  });
  const code = node('code', source);
  const pre = node('pre', '');
  pre.append(code);
  bar.append(copy);
  box.append(bar, pre);
  return box;
}
function renderMessage(message) {
  const item = node('article', '', 'message ' + message.role);
  item.append(node('strong', message.role === 'user' ? '你' : 'Vibe32 AI'));
  const pattern = /^```([^\r\n]*)\r?\n([\s\S]*?)^```[ \t]*\r?$/gm;
  let end = 0;
  if (message.role === 'assistant') {
    for (const match of message.content.matchAll(pattern)) {
      if (match.index > end) item.append(node('div', message.content.slice(end, match.index), 'prose'));
      item.append(snippet(match[1].trim(), match[2].replace(/\r?\n$/, '')));
      end = match.index + match[0].length;
    }
  }
  if (end < message.content.length) item.append(node('div', message.content.slice(end), 'prose'));
  el('welcome').hidden = true;
  chat.append(item);
}
messages.forEach(renderMessage);
el('settings').onclick = () => el('config').showModal();
el('done').onclick = () => el('config').close();
el('config').addEventListener('close', () => {
  el('key').value = '';
  el('config-status').textContent = '';
});
el('credentials').onsubmit = async event => {
  event.preventDefault();
  const field = el('key');
  const key = field.value.trim();
  if (!key) { el('config').close(); return; }
  const feedback = el('config-status');
  const save = el('save-settings');
  save.disabled = true;
  try {
    const response = await fetch('/api/key', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({key})
    });
    if (!response.ok) throw new Error('無法儲存金鑰。請從 USB 網址開啟 Vibe32，再試一次。');
    field.value = '';
    status.textContent = '已儲存 OpenAI API 金鑰。';
    el('config').close();
  } catch (error) {
    feedback.textContent = error instanceof TypeError ? '無法連到 USB 橋接程式。' : error.message;
  } finally {
    save.disabled = false;
  }
};
el('clear').onclick = () => {
  if (messages.length && !window.confirm('開始新對話並清除目前的記錄？')) return;
  pending?.abort();
  messages = [];
  chat.replaceChildren();
  el('welcome').hidden = false;
  status.textContent = '';
  save();
  prompt.focus();
};
document.querySelectorAll('.examples button').forEach(button => {
  button.onclick = () => { prompt.value = button.textContent; prompt.focus(); };
});
el('stop').onclick = () => pending?.abort();
prompt.addEventListener('keydown', event => {
  if (event.key === 'Enter' && (event.ctrlKey || event.metaKey) && !event.isComposing) el('composer').requestSubmit();
});
el('composer').onsubmit = async event => {
  event.preventDefault();
  if (pending || !prompt.value.trim()) return;
  const model = el('model').value.trim();
  if (!model) { el('config').showModal(); return; }
  if (location.hostname !== '127.0.0.1') {
    status.textContent = '請在這台電腦透過 USB 網址 http://127.0.0.1:8765/ 使用 AI。';
    return;
  }
  const conversation = messages;
  const user = {role: 'user', content: prompt.value.trim()};
  conversation.push(user);
  renderMessage(user);
  prompt.value = '';
  status.textContent = 'AI 正在回覆…';
  pending = new AbortController();
  const controller = pending;
  el('send').disabled = true;
  el('stop').hidden = false;
  const timeout = setTimeout(() => controller.abort(), 120000);
  window.scrollTo(0, document.body.scrollHeight);
  try {
    const response = await fetch('/api/chat', {
      method: 'POST',
      signal: controller.signal,
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({model, store: false, messages: [
        {role: 'system', content: 'You are Vibe32, a conversational coding assistant. Help implement, revise, debug and explain programs in any language. Use earlier messages as context. Put executable examples in fenced code blocks with the language name. Answer in the user’s language. Do not claim to have executed code or edited files unless that actually happened.'},
        ...conversation
      ]})
    });
    const result = await response.json();
    if (result.error?.code === 'missing_key') {
      el('config').showModal();
      throw new Error('請在 AI 設定輸入 OpenAI API 金鑰。');
    }
    if (!response.ok || result.error) throw new Error(result.error?.message || 'HTTP ' + response.status);
    const content = result.choices?.[0]?.message?.content;
    if (typeof content !== 'string' || !content.trim()) throw new Error('模型沒有回傳內容。');
    if (messages !== conversation) return;
    const reply = {role: 'assistant', content};
    conversation.push(reply);
    renderMessage(reply);
    status.textContent = result.choices[0].finish_reason === 'length' ? '回覆到達長度上限，可以請 AI 繼續。' : '';
    save();
    window.scrollTo(0, document.body.scrollHeight);
  } catch (error) {
    if (messages !== conversation) return;
    conversation.pop();
    chat.lastElementChild.remove();
    el('welcome').hidden = Boolean(messages.length);
    if (!prompt.value) prompt.value = user.content;
    status.textContent = controller.signal.aborted ? '回覆已停止或逾時。' :
      error instanceof TypeError ? '無法連到 USB 橋接程式。' : error.message;
  } finally {
    clearTimeout(timeout);
    pending = undefined;
    el('send').disabled = false;
    el('stop').hidden = true;
  }
};
</script>
</html>)VIBE32";
