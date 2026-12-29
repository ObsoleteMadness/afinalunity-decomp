/* The game uses threads, which a browser allows only to a page that came with two headers.  A web server that cannot send them, such as GitHub Pages, needs
 * this service worker: it fetches the page's own files as usual and adds the headers.  It keeps no copies.  index.html installs it when they are missing. */
'use strict';
addEventListener('install', () => skipWaiting());
addEventListener('activate', event => event.waitUntil(clients.claim()));
addEventListener('fetch', event => {
  const request = event.request;
  if (request.method !== 'GET' || new URL(request.url).origin !== location.origin) return;
  event.respondWith((async () => {
    const answer = await fetch(request, {cache: 'no-cache'});       /* ask whether there is a newer version: trek.js and trek.wasm must belong together */
    if (answer.type === 'opaqueredirect' || answer.type === 'error') return answer;
    const headers = new Headers(answer.headers);
    headers.set('Cross-Origin-Opener-Policy', 'same-origin');
    headers.set('Cross-Origin-Embedder-Policy', 'require-corp');
    return new Response(answer.body, {status: answer.status, statusText: answer.statusText, headers});
  })());
});
