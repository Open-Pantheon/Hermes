const defaultMainPort = 47989
/** The first port counted from the main one that Hermes does not use for a stream. */
const defaultOffset = 14

/** What the WebTransport listener does, as `/api/webtransport/status` reports it. */
export interface WebTransportStatus {
  state: string;
  port: number;
}

export interface WebTransportNotice {
  level: 'off' | 'ok' | 'warning' | 'danger';
  /** Key under `config` in the locale files. */
  message: string;
  port: number;
  /** The page shows something else than what runs. */
  unsaved: boolean;
}

/** The port set in `hestia_webtransport_port`, or 0 while it is off. */
export function webTransportPort(value: unknown): number {
  const port = Number(value ?? 0)
  return Number.isInteger(port) && port > 0 && port <= 65535 ? port : 0
}

export function defaultWebTransportPort(mainPort: unknown): number {
  return (Number(mainPort) || defaultMainPort) + defaultOffset
}

/** Whether a stream needs this UDP port itself. */
export function isStreamPort(port: number, mainPort: unknown): boolean {
  const offset = port - (Number(mainPort) || defaultMainPort)
  return offset >= 9 && offset <= 13
}

export function webTransportStatus(answer: unknown): WebTransportStatus | null {
  const { state, port } = (answer ?? {}) as { state?: unknown; port?: unknown }
  return typeof state === 'string' && typeof port === 'number' ? { state, port } : null
}

/** Ask Hermes what the listener does, or null when it doesn't say. */
export async function fetchWebTransportStatus(): Promise<WebTransportStatus | null> {
  try {
    const response = await fetch('./api/webtransport/status', { credentials: 'include' })
    return response.ok ? webTransportStatus(await response.json()) : null
  } catch {
    return null
  }
}

const levels: Record<string, WebTransportNotice['level']> = {
  unsupported: 'warning',
  off: 'off',
  listening: 'ok',
  stopped: 'warning',
  port_busy: 'danger',
  port_reserved: 'danger',
  identity: 'danger',
  failed: 'danger',
}

/** What to say about the listener. `wanted` is the port on the page, 0 for off. */
export function webTransportNotice(status: WebTransportStatus | null, wanted: number): WebTransportNotice | null {
  const level = status && levels[status.state]
  if (!level) return null
  return {
    level,
    message: `webtransport_${status.state}`,
    port: status.port,
    unsaved: status.state !== 'unsupported' && status.port !== wanted,
  }
}
