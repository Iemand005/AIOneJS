const native = require("./build/Release/AIOneNode.node");

exports.loadModel = native.loadModel;
exports.generate = native.generate;
exports.setSystemPrompt = native.setSystemPrompt;
exports.unloadModel = native.unloadModel;
exports.isLoaded = native.isLoaded;
