export function hello(): string;

export function loadModel(path: string): void;

export function generate(prompt: string, maxTokens?: number): string;

export function unloadModel(): void;

export function isLoaded(): boolean;
