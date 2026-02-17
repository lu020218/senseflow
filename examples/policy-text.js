const { createObserver } = require('../index');

const observer = createObserver({
  enable: { mouse: true, keyboard: true, window: true, text: true },
  events: {
    mouseClick: true,
    mouseDoubleClick: true,
    mouseDrag: true,
    mouseWheel: false,
    keyboardShortcut: true,
    windowFocus: false
  },
  text: {
    mode: 'uia-first',
    minIntervalMs: 500,
    captureOn: {
      click: false,
      doubleClick: true,
      drag: true,
      keyboardShortcut: true
    },
    shortcutAllowlist: ['Ctrl+Shift+S', 'Ctrl+Alt+C']
  },
  privacy: {
    blockApps: ['Code.exe'],
    recordText: true
  }
});

observer.on('event', (evt) => {
  console.log('[event]', evt);
});

observer.start();
console.log('Observer started with policy/text. Press Ctrl+C to stop.');

setTimeout(() => {
  observer.stop();
  console.log('Observer stopped.');
}, 60 * 1000);

process.on('SIGINT', () => {
  observer.stop();
  console.log('Observer stopped (SIGINT).');
  process.exit(0);
});
