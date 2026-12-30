/**
 * @file src_assets/common/assets/web/tests/webTransport.test.ts
 * @brief The WebTransport switch for Hestia, its port and its state.
 */
import { readFileSync } from 'node:fs'
import { join } from 'node:path'

import { describe, expect, it } from 'bun:test'

import { defaultWebTransportPort, isStreamPort, webTransportNotice, webTransportPort, webTransportStatus } from '../webTransport.ts'

const read = (path: string) => readFileSync(join(import.meta.dirname, path), 'utf8')

describe('webTransportPort', () => {
  it('is off without a port, as in Hermes', () => {
    for (const value of [0, '0', '', undefined, null, 'auto', '-1', 70000]) expect(webTransportPort(value)).toBe(0)
  })

  it('keeps the port of an existing configuration', () => {
    expect(webTransportPort('48123')).toBe(48123)
    expect(webTransportPort(48123)).toBe(48123)
  })
})

describe('defaultWebTransportPort', () => {
  it('follows the main port and is not used by the stream', () => {
    expect(defaultWebTransportPort(undefined)).toBe(48003)
    expect(defaultWebTransportPort('')).toBe(48003)
    expect(defaultWebTransportPort('50000')).toBe(50014)
    for (const port of ['', '50000']) expect(isStreamPort(defaultWebTransportPort(port), port)).toBe(false)
  })
})

describe('isStreamPort', () => {
  it('covers video, control, sound, microphone and the bandwidth test', () => {
    expect([47997, 47998, 48002, 48003].map(port => isStreamPort(port, 47989))).toEqual([false, true, true, false])
  })
})

describe('switched off', () => {
  // The page leaves a value equal to its default out of the saved file. Off is
  // only saved while the page and Hermes agree that no value means off.
  it('is the default of the page and of Hermes', () => {
    expect(read('../ConfigurationPage.vue')).toContain('"hestia_webtransport_port": 0,')
    expect(read('../../../../../src/config.h')).toContain('int webtransport_port {0};')
  })
})

describe('webTransportStatus', () => {
  it('reads the answer of Hermes and nothing else', () => {
    expect(webTransportStatus({ state: 'listening', port: 48003 })).toEqual({ state: 'listening', port: 48003 })
    for (const answer of [null, undefined, {}, 'listening', { state: 'listening' }, { status_code: 404, error: 'Not Found' }]) expect(webTransportStatus(answer)).toBeNull()
  })
})

describe('webTransportNotice', () => {
  const notice = (state: string, port: number, wanted: number) => webTransportNotice({ state, port }, wanted)

  it('says what the listener does', () => {
    expect(notice('off', 0, 0)).toEqual({ level: 'off', message: 'webtransport_off', port: 0, unsaved: false })
    expect(notice('listening', 48003, 48003)).toEqual({ level: 'ok', message: 'webtransport_listening', port: 48003, unsaved: false })
    expect(notice('port_busy', 48003, 48003)).toEqual({ level: 'danger', message: 'webtransport_port_busy', port: 48003, unsaved: false })
  })

  it('says when a change is not in use yet', () => {
    expect(notice('off', 0, 48003)?.unsaved).toBe(true)
    expect(notice('listening', 48003, 0)?.unsaved).toBe(true)
    expect(notice('listening', 48003, 48123)?.unsaved).toBe(true)
  })

  it('names a build without WebTransport, whatever is set', () => {
    const unsupported = { level: 'warning', message: 'webtransport_unsupported', port: 0, unsaved: false } as const
    expect(notice('unsupported', 0, 0)).toEqual(unsupported)
    expect(notice('unsupported', 0, 48003)).toEqual(unsupported)
  })

  it('says nothing it does not know', () => {
    expect(webTransportNotice(null, 48003)).toBeNull()
    expect(notice('starting', 48003, 48003)).toBeNull()
    expect(notice('something new', 48003, 48003)).toBeNull()
  })

  it('has an English text for every state Hermes can send', () => {
    const { config: english } = JSON.parse(read('../public/assets/locale/en.json'))
    const source = read('../../../../../src/confighttp.cpp')
    const body = source.slice(source.indexOf('json webtransport_status_json()'), source.indexOf('void getWebTransportStatus('))
    const states = [...body.matchAll(/"([a-z_]+)"/g)].map(match => match[1]!).filter(name => !['state', 'port', 'starting'].includes(name))
    expect(new Set(states).size).toBe(8)
    for (const state of states) expect(english[notice(state, 48003, 48003)!.message]).toBeTruthy()
  })
})
