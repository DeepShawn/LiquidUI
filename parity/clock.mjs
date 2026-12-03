// Both isolated pages start at the very same frame boundary. The spring solver uses
// document.timeline for its start, rAF timestamps to advance, and Date.now for activity.
export function installClock() {
  let now = 0;
  let sequence = 0;
  const frames = new Map();
  const timers = new Map();
  const cssStarts = new WeakMap();
  const epoch = Date.UTC(2026, 0, 1, 12);
  Date.now = () => epoch + now;
  Object.defineProperty(performance, "now", { value: () => now });
  Object.defineProperty(document.timeline, "currentTime", { get: () => now });
  Object.defineProperty(Event.prototype, "timeStamp", { get: () => now });
  window.requestAnimationFrame = callback => {
    frames.set(++sequence, callback);
    return sequence;
  };
  window.cancelAnimationFrame = id => frames.delete(id);
  function schedule(callback, delay, repeat, args) {
    timers.set(++sequence, { callback, at: now + Number(delay || 0), repeat, args });
    return sequence;
  }
  window.setTimeout = (fn, delay, ...args) => schedule(fn, delay, 0, args);
  window.setInterval = (fn, delay, ...args) => schedule(fn, delay, Math.max(1, delay || 0), args);
  window.clearTimeout = window.clearInterval = id => timers.delete(id);
  window.requestIdleCallback = fn => window.setTimeout(() => fn({ didTimeout: false, timeRemaining: () => 16 }), 16);
  window.cancelIdleCallback = window.clearTimeout;
  function seekCSS() {
    for (const animation of document.getAnimations()) {
      if (!cssStarts.has(animation)) {
        cssStarts.set(animation, now);
        animation.pause();
      }
      animation.currentTime = now - cssStarts.get(animation);
    }
  }
  // A task boundary allows pending React tasks and Vue's nextTick jobs to patch the DOM.
  const flush = () => scheduler.postTask(() => {}, { priority: "background" });
  window.advance = async ms => {
    if (ms % 16) throw new Error("Advance whole 16 ms frames");
    await flush();
    seekCSS();
    for (let elapsed = 0; elapsed < ms; elapsed += 16) {
      now += 16;
      for (const [id, timer] of [...timers]) {
        if (timer.at > now || !timers.has(id)) continue;
        if (timer.repeat) timer.at += timer.repeat;
        else timers.delete(id);
        timer.callback(...timer.args);
      }
      for (const [id, callback] of [...frames]) {
        if (frames.delete(id)) callback(now);
      }
      await flush();
      seekCSS();
    }
  };
}
