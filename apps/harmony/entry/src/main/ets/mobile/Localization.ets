import { translations } from './LocalizationData';

let languageProvider: (() => string) | undefined = undefined;

export function setLanguageProvider(provider: () => string): void {
  languageProvider = provider;
}

export function languageIndex(_tag: string): number {
  return 0;
}

export function currentLanguage(): number {
  return 0;
}

export function tr(key: string, args: string[] = []): string {
  // The pure models can also run before an ability installs its locale provider.
  const values = translations[key];
  let text = values ? values[0] || key : key;
  // A single replacement pass avoids interpreting placeholder-like user data.
  text = text.replace(/\{(\d+)\}/g, (match: string, index: string) => {
    const value = args[Number(index)];
    return value === undefined ? match : value;
  });
  return text;
}
