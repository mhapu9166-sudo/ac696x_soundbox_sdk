# tal_ble_beacon_remote

负责人：黄伟镇；功能描述：ble_beacon接收端数据处理

组件中的 tal_ble_beacon_info_save 函数位WEAK 函数，因为涉及FLASH存储，需要用户在应用层进行实例化。