export function loadModel(path: string): void;

export function generate(prompt: string, maxTokens?: number): string;

export interface ChatMessage {
    role: "user" | "assistant";
    content: string;
}

export function generateChat(messages: ChatMessage[], maxTokens?: number): string;

export function setSystemPrompt(prompt: string): void;

export function clearContext(): void;

export function unloadModel(): void;

export function isLoaded(): boolean;
