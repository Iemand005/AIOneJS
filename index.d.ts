export function loadModel(path: string): void;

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
