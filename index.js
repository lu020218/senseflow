const { BehaviorObserver } = require('./build/Release/addon.node');

class BehaviorObserverWrapper {
  constructor(options = {}) {
    this.native = new BehaviorObserver();
    this.native.configure(options);
  }

  on(event, handler) {
    if (event !== 'event') return;
    this.native.onEvent(handler);
  }

  start() {
    this.native.start();
  }

  stop() {
    this.native.stop();
  }

  close() {
    if (this.native && typeof this.native.close === 'function') {
      this.native.close();
    } else if (this.native) {
      this.native.stop();
    }
  }

  configure(options) {
    this.native.configure(options);
  }
}

function createObserver(options = {}) {
  return new BehaviorObserverWrapper(options);
}

module.exports = {
  BehaviorObserver,
  createObserver
};
