const backend = process.env.AIONE_NODE_BACKEND === "vulkan" ? "Release-Vulkan" : "Release";

const native = require(`./build/${backend}/AIOneNode.node`);

module.exports = native;
