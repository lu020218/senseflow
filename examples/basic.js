const { createObserver } = require('../index');

const observer = createObserver({
  enable: { mouse: true, keyboard: true, window: true, text: true },
  text: { mode: 'uia-first' },
  privacy: { allowApps: [], blockApps: [], recordText: false }
});

observer.on('event', (evt) => {
  console.log('[event]', evt);
});

observer.start();
console.log('Observer started. Press Ctrl+C to stop.');

setTimeout(() => {
  observer.stop();
  console.log('Observer stopped.');
}, 60 * 1000);

process.on('SIGINT', () => {
  observer.stop();
  console.log('Observer stopped (SIGINT).');
  process.exit(0);
});
