const $ = id => document.getElementById(id);
let audioURL = null, audioData = null, audioSeconds = 0;
let recorder = null, micStream = null, timer = null, started = 0;
let recording = false, preparing = false, busy = false, requestingMic = false;
let previousId = null, rounds = 0, controller = null;

function status(text) { $('status').textContent = text; }
function showError(text) { $('error').textContent = text; $('error').hidden = !text; }
function controls() {
  $('record').disabled = busy || preparing || requestingMic;
  $('upload').disabled = busy || preparing || recording || requestingMic;
  $('send').disabled = busy || preparing || recording || !audioData || !$('key').value.trim() || !$('model').value.trim();
  for (const id of ['key', 'model', 'context', 'reset']) $(id).disabled = busy || recording || preparing || requestingMic;
  $('cancel').hidden = !busy;
  $('record').textContent = recording ? '结束录音' : requestingMic ? '等待麦克风权限…' : '开始录音';
  $('recorder').classList.toggle('recording', recording);
}
function resetConversation() {
  previousId = null; rounds = 0;
  $('messages').replaceChildren(); $('empty').hidden = false; $('details').hidden = true;
  $('diagnostics').textContent = ''; showError(''); status('新对话 · 不引用之前的内容');
}
$('reset').onclick = resetConversation;
$('key').addEventListener('input', () => { previousId = null; controls(); });
$('model').addEventListener('input', () => { previousId = null; controls(); });
$('context').onchange = () => { previousId = null; status($('context').checked ? '连续对话已开启，从下一条语音开始' : '单轮模式 · 每条问题独立回答'); };

function clearAudio() {
  audioData = null; audioSeconds = 0;
  if (audioURL) URL.revokeObjectURL(audioURL);
  audioURL = null; $('audio').removeAttribute('src'); $('audio').load(); $('preview').hidden = true;
}

// Normalize browser recordings and uploads to the same documented audio format.
async function prepareAudio(blob, name) {
  preparing = true; clearAudio(); showError(''); status('正在本地处理音频…'); controls();
  let ctx;
  try {
    if (blob.size > 12 * 1024 * 1024) throw new Error('文件超过 12 MB，请上传更短的音频。');
    ctx = new AudioContext();
    const decoded = await ctx.decodeAudioData(await blob.arrayBuffer());
    if (decoded.duration < 0.2 || decoded.duration > 60.05) throw new Error('请使用 0.2～60 秒的短音频。');
    const sampleCount = Math.floor(decoded.duration * 16000);
    const offline = new OfflineAudioContext(1, sampleCount, 16000);
    const source = offline.createBufferSource(); source.buffer = decoded; source.connect(offline.destination); source.start();
    const mono = (await offline.startRendering()).getChannelData(0);
    const wav = new ArrayBuffer(44 + mono.length * 2), view = new DataView(wav);
    const ascii = (at, text) => [...text].forEach((c, i) => view.setUint8(at + i, c.charCodeAt(0)));
    ascii(0, 'RIFF'); view.setUint32(4, 36 + mono.length * 2, true); ascii(8, 'WAVE'); ascii(12, 'fmt ');
    view.setUint32(16, 16, true); view.setUint16(20, 1, true); view.setUint16(22, 1, true);
    view.setUint32(24, 16000, true); view.setUint32(28, 32000, true); view.setUint16(32, 2, true); view.setUint16(34, 16, true);
    ascii(36, 'data'); view.setUint32(40, mono.length * 2, true);
    for (let i = 0; i < mono.length; i++) { const s = Math.max(-1, Math.min(1, mono[i])); view.setInt16(44 + i * 2, s < 0 ? s * 32768 : s * 32767, true); }
    const wavBlob = new Blob([wav], { type: 'audio/wav' });
    audioData = await new Promise((resolve, reject) => { const reader = new FileReader(); reader.onload = () => resolve(reader.result); reader.onerror = reject; reader.readAsDataURL(wavBlob); });
    audioSeconds = mono.length / 16000; audioURL = URL.createObjectURL(wavBlob);
    $('audio').src = audioURL; $('preview').hidden = false;
    $('audio-info').textContent = `${name} · ${audioSeconds.toFixed(1)} 秒 · WAV / 16 kHz / 单声道`;
    $('record-label').textContent = '语音准备好了'; $('clock').textContent = `${audioSeconds.toFixed(1)} 秒 · 可以试听后发送`;
    status('音频已就绪，填写 Key 后点击发送');
  } catch (error) {
    showError(error.message || '浏览器无法解码这个音频，请尝试 WAV、MP3 或 M4A。'); status('音频处理失败');
    $('record-label').textContent = '请重新录音或上传';
  } finally { if (ctx) await ctx.close().catch(() => {}); preparing = false; controls(); }
}

function stopRecording() {
  if (!recording) return;
  clearInterval(timer); timer = null; recording = false; preparing = true;
  recorder.stop(); micStream?.getTracks().forEach(t => t.stop()); micStream = null; controls();
}
$('record').onclick = async () => {
  if (recording) return stopRecording();
  if (!navigator.mediaDevices?.getUserMedia || !window.MediaRecorder) { showError('当前浏览器不支持录音，请使用 Chrome 打开本地地址，或上传音频。'); return; }
  requestingMic = true; showError(''); controls();
  try {
    micStream = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: true, noiseSuppression: true }, video: false });
    const chunks = [];
    recorder = new MediaRecorder(micStream);
    recorder.ondataavailable = event => { if (event.data.size) chunks.push(event.data); };
    recorder.onstop = () => { const blob = new Blob(chunks, { type: recorder.mimeType }); prepareAudio(blob, '麦克风录音'); };
    recorder.onerror = () => { showError('录音失败，请重新尝试。'); stopRecording(); };
    clearAudio(); recorder.start(); recording = true; started = Date.now();
    $('record-label').textContent = '正在听你说话…'; status('录音中 · 尚未发送到模型');
    const tick = () => { const elapsed = (Date.now() - started) / 1000; $('clock').textContent = `${elapsed.toFixed(1)} / 60 秒`; if (elapsed >= 59.5) stopRecording(); };
    tick(); timer = setInterval(tick, 100);
  } catch (error) {
    micStream?.getTracks().forEach(t => t.stop()); micStream = null;
    showError(error.name === 'NotAllowedError' ? '麦克风权限未允许。请在浏览器地址栏开启麦克风，或使用“上传音频”。' : `无法开始录音：${error.message}`);
  } finally { requestingMic = false; controls(); }
};
$('upload').onclick = () => $('file').click();
$('file').onchange = () => { const file = $('file').files[0]; $('file').value = ''; if (file) prepareAudio(file, file.name); };
$('cancel').onclick = () => controller?.abort();

$('send').onclick = async () => {
  if ($('send').disabled) return;
  busy = true; showError(''); controls();
  const then = performance.now();
  status('正在提交录音并等待回答…');
  const wait = setInterval(() => status(`模型回答中 · 已等待 ${Math.floor((performance.now() - then) / 1000)} 秒`), 1000);
  controller = new AbortController();
  try {
    const response = await fetch('/api/ask', {
      method: 'POST', headers: { 'Content-Type': 'application/json' }, signal: controller.signal,
      body: JSON.stringify({ apiKey: $('key').value.trim(), model: $('model').value.trim(), audio: audioData,
        previousResponseId: $('context').checked ? previousId : null }),
    });
    const data = await response.json();
    $('details').hidden = false; $('diagnostics').textContent = JSON.stringify(data, null, 2);
    if (!response.ok) {
      let help = '';
      if (response.status === 401) help = '\n请核对 API Key 是否完整、有效。';
      else if (response.status === 403) help = '\n请检查该 Key 的项目权限和模型是否已开通。';
      else if (response.status === 429) help = '\n请检查额度/余额或稍后重试。';
      else if (/previous|response.*not.*found|expired/i.test(data.error || '')) help = '\n会话可能已过期，请点“新对话”再试。';
      throw new Error(`${data.error || '请求失败'}${help}${data.code ? `\n错误码：${data.code}` : ''}`);
    }
    if ($('context').checked && data.responseId) previousId = data.responseId;
    rounds++;
    const item = document.createElement('article'); item.className = 'message';
    const meta = document.createElement('div'); meta.className = 'meta'; meta.textContent = `第 ${rounds} 次回答 · 语音 ${audioSeconds.toFixed(1)} 秒`;
    const answer = document.createElement('div'); answer.className = 'answer'; answer.textContent = data.answer;
    const metrics = document.createElement('div'); metrics.className = 'metrics';
    metrics.textContent = `${(data.elapsedMs / 1000).toFixed(1)} 秒 · 输入 ${data.usage?.input_tokens ?? '—'} tokens · 输出 ${data.usage?.output_tokens ?? '—'} tokens${data.warning ? `\n${data.warning}` : ''}`;
    item.append(meta, answer, metrics); $('messages').append(item); $('empty').hidden = true;
    $('messages').scrollTop = $('messages').scrollHeight;
    status(data.warning ? '收到部分回答，可查看详情' : $('context').checked ? '回答完成 · 可以录下一个追问' : '回答完成 · 单轮模式');
  } catch (error) {
    showError(error.name === 'AbortError' ? '已取消等待。已发送的请求可能已计费，本次未更新会话 ID。' : error.message);
    status(error.name === 'AbortError' ? '已取消' : '请求未成功');
  } finally { clearInterval(wait); busy = false; controller = null; controls(); }
};
addEventListener('pagehide', () => { controller?.abort(); clearInterval(timer); micStream?.getTracks().forEach(t => t.stop()); });
controls();
