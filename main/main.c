#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <driver/gpio.h>
#include <led_strip.h>

#define LED_PIN GPIO_NUM_48
#define BOOT_PIN GPIO_NUM_0
#define LED_COUNT 1

void app_main(void)
{
    printf("--- Chuong trinh bat dau khoi tao ---\n");

    // 1. Cấu hình chân BOOT_PIN (IO0) làm nút nhấn Input
    gpio_reset_pin(BOOT_PIN);
    gpio_set_direction(BOOT_PIN, GPIO_MODE_INPUT);

    // 2. Cấu hình driver LED Strip sử dụng bộ định thời RMT
    led_strip_handle_t led_strip;
    
    led_strip_config_t strip_config = {
        .max_leds = LED_COUNT,
        .strip_gpio_num = LED_PIN,
    };
    
    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,    // BẮT BUỘC: Xác định nguồn xung clock để tránh bị crash mạch
        .resolution_hz = 10 * 1000 * 1000, // Tần số 10 MHz
        .flags.with_dma = false,           // Tắt DMA vì chỉ điều khiển 1 bóng LED nhằm tiết kiệm RAM
    };

    // Khởi tạo thiết bị LED
    esp_err_t ret = led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip);
    if (ret != ESP_OK) {
        printf("Khoi tao LED that bai! Ma loi: %d\n", ret);
        return;
    }
    printf("Khoi tao phan cung thanh cong! Hay bam nut BOOT de test.\n");
    
    // 3. Khai báo các biến quản lý trạng thái nút nhấn và LED
    bool last_button_state = true; // Mặc định nút BOOT có trở kéo lên nguồn (Thả ra = true)
    bool led_on = false;           // Trạng thái đèn ban đầu là TẮT

    while (1)
    {
        // Đọc trạng thái thực tế của nút nhấn tại chu kỳ này (Nhấn vào = false, Thả ra = true)
        bool current_button_state = gpio_get_level(BOOT_PIN);
        
        // Thuật toán phát hiện sườn xuống (Hành động nhấn nút: Trước đó thả, hiện tại nhấn)
        if (last_button_state == true && current_button_state == false) {
            
            led_on = !led_on; // Đảo trạng thái LED (Bật thành Tắt, Tắt thành Bật)
            
            // In log ra màn hình Terminal để kiểm tra xem nút nhấn có ăn hay không
            printf("Nut BOOT da duoc bam! Trang thai LED hien tai: %s\n", led_on ? "BAT" : "TAT");

            if (led_on) {
                // Đặt pixel số 0 thành màu Đỏ (R=255, G=0, B=0)
                led_strip_set_pixel(led_strip, 0, 30, 30, 30); 
            } else {
                // Xóa toàn bộ màu (Tắt LED)
                led_strip_clear(led_strip); 
            }
            
            // Đẩy dữ liệu cấu hình xuống bóng LED để cập nhật màu sắc thực tế
            led_strip_refresh(led_strip);
        }
        
        // Lưu lại trạng thái của chu kỳ này để làm cơ sở so sánh cho chu kỳ 50ms kế tiếp
        last_button_state = current_button_state;
        
        // Chờ 50ms: Vừa dùng để chống nhiễu phím (Debounce), vừa nhường CPU cho FreeRTOS chạy tác vụ khác
        vTaskDelay(50 / portTICK_PERIOD_MS); 
    }
}