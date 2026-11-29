const backend = process.env.AIONE_NODE_BACKEND === "cpu" ? "Release" : "Release-Vulkan";

const native = require(`./build/${backend}/AIOneNode.node`);

module.exports = native;
