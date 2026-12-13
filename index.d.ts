export interface LoadOptions {
    /** Number of layers to offload to the GPU. -1 = all. */
    gpuLayers?: number;
    /** Context length in tokens. */
    contextLength?: number;
    /** Do not keep a host copy of the model weights. */
    noHost?: boolean;
}

export function loadModel(path: string, options?: LoadOptions): void;

export function generate(prompt: string, maxTokens?: number): string;

export interface GenerationResult {
    output: string;
    reasoning: string;
}

export function generateWithReasoning(prompt: string, maxTokens?: number): GenerationResult;

export interface ChatMessage {
    role: "user" | "assistant";
    content: string;
}

export function generateChat(messages: ChatMessage[], maxTokens?: number): string;

export function generateChatWithReasoning(messages: ChatMessage[], maxTokens?: number): GenerationResult;

export function setSystemPrompt(prompt: string): void;

export function setReasoningEnabled(enabled: boolean): void;

export function clearContext(): void;

export function unloadModel(): void;

export function isLoaded(): boolean;

/**
 * Returns a human-readable description of the compute device used for
 * offloading, e.g. "NVIDIA GeForce RTX 4060 (8.0 GiB VRAM)".
 */
export function getGPUDeviceName(): string;
