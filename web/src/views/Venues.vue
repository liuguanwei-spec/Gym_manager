<script setup>
import {

} from 'element-plus'
import CrudPage from '../components/CrudPage.vue'

const fields = [
  { prop: 'venueId', label: '场地号', required: true, key: true },
  { prop: 'name', label: '场地名称', required: true },
  { prop: 'capacity', label: '容量', required: true, append: '人', suffix: ' 人', placeholder: '1–100000 的整数' }
]
</script>

<template>
  <CrudPage title="场地" resource="venues" key-field="venueId" :columns="fields" :fields="fields"
            search-placeholder="场地号 / 名称" />
</template>
