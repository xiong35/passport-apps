import { test } from 'node:test';
import assert from 'node:assert/strict';
import { once } from 'node:events';
import { createServer } from './server.mjs';

function wavData(seconds = 1) {
  const wav = Buffer.alloc(44 + 32000 * seconds);
  wav.write('RIFF'); wav.writeUInt32LE(wav.length - 8, 4); wav.write('WAVE', 8); wav.write('fmt ', 12);
  wav.writeUInt32LE(16, 16); wav.writeUInt16LE(1, 20); wav.writeUInt16LE(1, 22);
  wav.writeUInt32LE(16000, 24); wav.writeUInt32LE(32000, 28); wav.writeUInt16LE(2, 32); wav.writeUInt16LE(16, 34);
  wav.write('data', 36); wav.writeUInt32LE(wav.length - 44, 40);
  return `data:audio/wav;base64,${wav.toString('base64')}`;
}
const key = 'test-placeholder-not-a-real-key';
const body = () => ({ apiKey: key, model: 'doubao-seed-2-1-lite-260915', audio: wavData() });
const result = (status = 'completed') => new Response(JSON.stringify({ id: 'resp_test', status,
  output: [{ type: 'reasoning', summary: [] }, { type: 'message', content: [{ type: 'output_text', text: '这是测试回答。' }] }],
  usage: { input_tokens: 12, output_tokens: 8 } }), { headers: { 'Content-Type': 'application/json', 'x-request-id': 'request-test' } });

async function fixture(t, impl) {
  const server = createServer({ fetchImpl: impl });
  server.listen(0, '127.0.0.1'); await once(server, 'listening');
  t.after(() => new Promise(resolve => { server.closeAllConnections(); server.close(resolve); }));
  const base = `http://127.0.0.1:${server.address().port}`;
  return { base, send: (payload, headers = {}) => fetch(`${base}/api/ask`, { method: 'POST',
    headers: { 'Content-Type': 'application/json', ...headers }, body: JSON.stringify(payload) }) };
}

test('serves local UI without caching and rejects requests without a key before reaching Ark', async t => {
  let calls = 0;
  const { base, send } = await fixture(t, () => { calls++; return result(); });
  const page = await fetch(base);
  assert.equal(page.status, 200); assert.equal(page.headers.get('cache-control'), 'no-store');
  assert.match(await page.text(), /语音问答实验室/);
  const response = await send({ ...body(), apiKey: '' });
  assert.equal(response.status, 400); assert.equal(calls, 0);
});

test('sends direct audio with the documented Responses schema and returns text, ID and usage', async t => {
  let actual;
  const { send } = await fixture(t, async (url, options) => { actual = { url, options }; return result(); });
  const response = await send(body()); const data = await response.json();
  assert.equal(response.status, 200); assert.equal(data.answer, '这是测试回答。');
  assert.equal(data.responseId, 'resp_test'); assert.equal(data.usage.input_tokens, 12);
  assert.equal(actual.url, 'https://ark.cn-beijing.volces.com/api/v3/responses');
  assert.equal(actual.options.headers.Authorization, `Bearer ${key}`);
  const payload = JSON.parse(actual.options.body);
  assert.equal(payload.input[0].content[0].type, 'input_audio');
  assert.equal(payload.input[0].content[0].audio_url, body().audio);
  assert.equal(payload.thinking.type, 'disabled'); assert.equal(payload.store, true);
  assert.equal(payload.previous_response_id, undefined);
  assert.ok(!JSON.stringify(data).includes(key));
});

test('forwards the previous response ID for a follow-up without sending local history', async t => {
  let payload;
  const { send } = await fixture(t, async (_, options) => { payload = JSON.parse(options.body); return result(); });
  const response = await send({ ...body(), previousResponseId: 'resp_previous' });
  assert.equal(response.status, 200); assert.equal(payload.previous_response_id, 'resp_previous');
  assert.equal(payload.input.length, 1);
});

test('surfaces upstream auth errors while redacting any echoed key', async t => {
  const { send } = await fixture(t, () => new Response(JSON.stringify({ error: { code: 'InvalidApiKey', message: `Invalid: ${key}` } }), { status: 401 }));
  const response = await send(body()); const text = await response.text();
  assert.equal(response.status, 401); assert.ok(!text.includes(key)); assert.match(text, /InvalidApiKey/);
});

test('does not advance the conversation when a partial response is returned', async t => {
  const { send } = await fixture(t, () => result('incomplete'));
  const data = await (await send(body())).json();
  assert.equal(data.responseId, null); assert.equal(data.answer, '这是测试回答。'); assert.ok(data.warning);
});

test('rejects foreign origins and invalid or overly long WAV files before contacting Ark', async t => {
  let calls = 0;
  const { send } = await fixture(t, () => { calls++; return result(); });
  assert.equal((await send(body(), { Origin: 'https://example.com' })).status, 403);
  assert.equal((await send({ ...body(), audio: 'data:audio/wav;base64,AAAA' })).status, 400);
  assert.equal((await send({ ...body(), audio: wavData(61) })).status, 400);
  assert.equal(calls, 0);
});

test('returns a useful network error without exposing internal transport details', async t => {
  const { send } = await fixture(t, () => { throw new Error(`private transport ${key}`); });
  const response = await send(body()); const data = await response.json();
  assert.equal(response.status, 502); assert.match(data.error, /无法连接/); assert.ok(!JSON.stringify(data).includes(key));
});
