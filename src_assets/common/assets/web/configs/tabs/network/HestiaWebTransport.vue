<script setup lang="ts">
import type { Configuration } from '../../../config-types'
import { computed, onBeforeUnmount, onMounted, ref } from 'vue'
import Checkbox from '../../../Checkbox.vue'
import { defaultWebTransportPort, fetchWebTransportStatus, isStreamPort, webTransportNotice, webTransportPort } from '../../../webTransport'
import type { WebTransportStatus } from '../../../webTransport'

const props = defineProps<{ config: Configuration }>()

const config = ref(props.config)
const status = ref<WebTransportStatus | null>(null)

const port = computed(() => webTransportPort(config.value.hestia_webtransport_port))
const notice = computed(() => webTransportNotice(status.value, port.value))
const unsupported = computed(() => status.value?.state === 'unsupported')

// Kept apart from the port, which is empty for a moment while someone types.
const switchedOn = ref(port.value !== 0)
let lastPort = port.value
const enabled = computed({
  get: () => switchedOn.value,
  set: on => {
    if (!on) lastPort = port.value
    switchedOn.value = on
    config.value.hestia_webtransport_port = on ? lastPort || defaultWebTransportPort(config.value.port) : 0
  },
})

function completePort() {
  config.value.hestia_webtransport_port = port.value || defaultWebTransportPort(config.value.port)
}

const icons = { off: 'fa-circle-minus', ok: 'fa-circle-check', warning: 'fa-circle-exclamation', danger: 'fa-triangle-exclamation' }

// The state changes when Hermes restarts or the port becomes free.
let timer: ReturnType<typeof setInterval> | undefined
async function refresh() {
  status.value = await fetchWebTransportStatus() ?? status.value
}
onMounted(() => {
  void refresh()
  timer = setInterval(refresh, 5000)
})
onBeforeUnmount(() => clearInterval(timer))
</script>

<template>
  <div class="mb-3">
    <fieldset :disabled="unsupported && !enabled">
      <Checkbox class="form-switch" id="hestia_webtransport" locale-prefix="config" v-model="enabled" default="false"></Checkbox>
    </fieldset>

    <div v-if="enabled" class="mt-3">
      <label for="hestia_webtransport_port" class="form-label">{{ $t('config.hestia_webtransport_port') }}</label>
      <input id="hestia_webtransport_port" type="number" min="1024" max="65535" step="1" class="form-control"
             :placeholder="String(defaultWebTransportPort(config.port))"
             v-model="config.hestia_webtransport_port" @change="completePort" />
      <div class="form-text">{{ $t('config.hestia_webtransport_port_desc') }}</div>
      <div class="alert alert-danger mt-2 mb-0" v-if="isStreamPort(port, config.port)">
        <i class="fa-solid fa-xl fa-triangle-exclamation"></i> {{ $t('config.webtransport_port_reserved', { port }) }}
      </div>
    </div>

    <div role="status">
      <p v-if="notice" class="webtransport-state">
        <i class="fa-solid fa-fw" :class="[icons[notice.level], `webtransport-${notice.level}`]" aria-hidden="true"></i>
        <span>{{ $t(`config.${notice.message}`, { port: notice.port }) }}{{ notice.unsaved ? ` ${$t('config.webtransport_unsaved')}` : '' }}</span>
      </p>
    </div>
  </div>
</template>

<style scoped>
.webtransport-state {
  display: flex;
  gap: .5rem;
  margin: .85rem 0 0;
}

.webtransport-state > i {
  margin-top: .25rem;
}

.webtransport-off {
  color: var(--bs-secondary-color);
}

.webtransport-ok {
  color: var(--bs-success-text-emphasis);
}

.webtransport-warning {
  color: var(--bs-warning-text-emphasis);
}

.webtransport-danger {
  color: var(--bs-danger-text-emphasis);
}
</style>
