const native = require("./build/Release/AIOneNode.node");

exports.hello = native.hello;
exports.loadModel = native.loadModel;
exports.generate = native.generate;
exports.unloadModel = native.unloadModel;
exports.isLoaded = native.isLoaded;
