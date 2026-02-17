const assert = require('assert');

const sdk = require('../index');

assert.strictEqual(typeof sdk.createObserver, 'function', 'createObserver should exist');
assert.strictEqual(typeof sdk.BehaviorObserver, 'function', 'BehaviorObserver should exist');
assert.strictEqual(typeof sdk.EasyWordsDataProvider, 'undefined', 'EasyWordsDataProvider should be removed');
assert.strictEqual(typeof sdk.EasyWords, 'undefined', 'EasyWords should be removed');

const observer = sdk.createObserver({
  enable: { mouse: true, keyboard: false, window: true, text: false },
  events: { mouseClick: true, mouseWheel: false, mouseDrag: false },
  sampling: { mouseHz: 30, keyBurstMs: 250 },
  debounce: { dragMs: 30, doubleClickMs: 250 }
});

assert.strictEqual(typeof observer.on, 'function', 'observer.on should exist');
assert.strictEqual(typeof observer.start, 'function', 'observer.start should exist');
assert.strictEqual(typeof observer.stop, 'function', 'observer.stop should exist');
assert.strictEqual(typeof observer.close, 'function', 'observer.close should exist');
assert.strictEqual(typeof observer.configure, 'function', 'observer.configure should exist');

observer.configure({ privacy: { allowApps: ['Code.exe'], blockApps: [], recordText: false } });
observer.close();

console.log('smoke test passed');
