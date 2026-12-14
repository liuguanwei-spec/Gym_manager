<script setup>
import {
  ElOption, ElSelect
} from 'element-plus'
defineProps({ items: Array })
</script>

<template>
  <el-select filterable class="full">
    <el-option v-for="o in items" :key="o.value" :label="o.label" :value="o.value" :disabled="o.disabled" />
  </el-select>
</template>
