import { useSyncExternalStore } from 'react'

/*
 * Site sound: one on/off setting for the Home music and the button clicks.
 * It is off by default and remembered in localStorage. Audio only starts
 * after the visitor interacts with the page, so nothing ever autoplays.
 */

const STORAGE_KEY = 'emi-portfolio-sound'
const MUSIC_SRC = '/audio/home-theme.mp3'
const MUSIC_VOLUME = 0.35
const KNOCK_VOLUME = 0.42
const TAP_VOLUME = 0.6

const listeners = new Set<() => void>()
let enabled = readStoredSetting()

let context: AudioContext | null = null
let musicGain: GainNode | null = null
let musicSource: AudioBufferSourceNode | null = null
let musicBuffer: Promise<AudioBuffer> | null = null
let musicWanted = false
let clickNoise: AudioBuffer | null = null

function readStoredSetting() {
  try {
    return window.localStorage.getItem(STORAGE_KEY) === 'on'
  } catch {
    return false
  }
}

function getContext() {
  if (!context) {
    const AudioContextClass =
      window.AudioContext ??
      (window as unknown as { webkitAudioContext?: typeof AudioContext })
        .webkitAudioContext
    if (!AudioContextClass) return null
    context = new AudioContextClass()
  }
  return context
}

function loadMusic(ctx: AudioContext) {
  musicBuffer ??= fetch(MUSIC_SRC)
    .then((response) => response.arrayBuffer())
    .then((data) => ctx.decodeAudioData(data))
  return musicBuffer
}

async function playMusicNow() {
  const ctx = getContext()
  if (!ctx || musicSource) return
  if (ctx.state === 'suspended') await ctx.resume().catch(() => undefined)
  // Browsers keep audio locked until the first click or tap.
  if (ctx.state !== 'running') return

  let buffer: AudioBuffer
  try {
    buffer = await loadMusic(ctx)
  } catch {
    musicBuffer = null
    return
  }
  if (!musicWanted || !enabled || musicSource) return

  const gain = ctx.createGain()
  gain.gain.setValueAtTime(0, ctx.currentTime)
  gain.gain.linearRampToValueAtTime(MUSIC_VOLUME, ctx.currentTime + 2)
  gain.connect(ctx.destination)

  const source = ctx.createBufferSource()
  source.buffer = buffer
  source.loop = true
  source.connect(gain)
  source.start()

  musicGain = gain
  musicSource = source
}

function fadeOutMusic() {
  const ctx = context
  const source = musicSource
  const gain = musicGain
  musicSource = null
  musicGain = null
  if (!ctx || !source || !gain) return

  gain.gain.cancelScheduledValues(ctx.currentTime)
  gain.gain.setValueAtTime(gain.gain.value, ctx.currentTime)
  gain.gain.linearRampToValueAtTime(0, ctx.currentTime + 0.6)
  source.stop(ctx.currentTime + 0.65)
}

function syncMusic() {
  if (musicWanted && enabled) void playMusicNow()
  else fadeOutMusic()
}

/** Ask for the Home music. It plays only while sound is on. */
export function requestMusic(wanted: boolean) {
  musicWanted = wanted
  syncMusic()
}

export function setSoundEnabled(next: boolean) {
  enabled = next
  try {
    window.localStorage.setItem(STORAGE_KEY, next ? 'on' : 'off')
  } catch {
    // Private browsing can block storage; the toggle still works for this visit.
  }
  listeners.forEach((listener) => listener())
  syncMusic()
}

export function useSoundEnabled() {
  return useSyncExternalStore(
    (listener) => {
      listeners.add(listener)
      return () => listeners.delete(listener)
    },
    () => enabled,
    () => false,
  )
}

function getClickNoise(ctx: AudioContext) {
  if (!clickNoise) {
    clickNoise = ctx.createBuffer(1, ctx.sampleRate * 0.05, ctx.sampleRate)
    const samples = clickNoise.getChannelData(0)
    for (let i = 0; i < samples.length; i++) samples[i] = Math.random() * 2 - 1
  }
  return clickNoise
}

/**
 * A dry, stony "tick", synthesized on the spot: a short knock that drops in
 * pitch, plus a tiny burst of filtered noise for the tap at the front.
 */
export function playClick() {
  if (!enabled) return
  const ctx = getContext()
  if (!ctx) return
  if (ctx.state === 'suspended') void ctx.resume()

  const now = ctx.currentTime

  const knock = ctx.createOscillator()
  const knockGain = ctx.createGain()
  knock.type = 'triangle'
  knock.frequency.setValueAtTime(420, now)
  knock.frequency.exponentialRampToValueAtTime(240, now + 0.025)
  knockGain.gain.setValueAtTime(0.0001, now)
  knockGain.gain.exponentialRampToValueAtTime(KNOCK_VOLUME, now + 0.002)
  knockGain.gain.exponentialRampToValueAtTime(0.0001, now + 0.045)
  knock.connect(knockGain)
  knockGain.connect(ctx.destination)
  knock.start(now)
  knock.stop(now + 0.055)

  const tap = ctx.createBufferSource()
  const tapFilter = ctx.createBiquadFilter()
  const tapGain = ctx.createGain()
  tap.buffer = getClickNoise(ctx)
  tapFilter.type = 'bandpass'
  tapFilter.frequency.value = 2200
  tapGain.gain.setValueAtTime(TAP_VOLUME, now)
  tapGain.gain.exponentialRampToValueAtTime(0.0001, now + 0.014)
  tap.connect(tapFilter)
  tapFilter.connect(tapGain)
  tapGain.connect(ctx.destination)
  tap.start(now)
  tap.stop(now + 0.016)
}

let clickListenerInstalled = false

/**
 * Plays the click for any button or link press, and unlocks audio on the
 * visitor's first interaction so remembered music can start.
 */
export function installClickSounds() {
  if (clickListenerInstalled) return
  clickListenerInstalled = true

  document.addEventListener(
    'pointerdown',
    (event) => {
      const target = event.target as Element | null
      if (target?.closest('button, a, [role="button"]')) playClick()
      syncMusic()
    },
    { capture: true },
  )
  document.addEventListener('keydown', (event) => {
    const target = event.target as Element | null
    if (
      (event.key === 'Enter' || event.key === ' ') &&
      target?.closest('button, a, [role="button"]')
    ) {
      playClick()
    }
    syncMusic()
  })
}
