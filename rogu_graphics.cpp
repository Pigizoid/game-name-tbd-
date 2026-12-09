#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX

#include "rogu_graphics.h"

#include <windows.h>
#include <wincodec.h>
#include <vector>
#include <random>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <tuple>
#include <cmath>
#include <chrono>
#include <set>
#include <unordered_set>
#include <unordered_map>
#include <cstdint>
#include <climits>
#include <algorithm>

#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>



#include <cassert>

#ifndef ENABLE_RASTER_PROFILING
#define ENABLE_RASTER_PROFILING 0
#endif
double PI = 3.141592654;

const unsigned int THREAD_COUNT = std::max(1u, std::thread::hardware_concurrency()); //to prevent 0 threads

struct RasterCounters {
    bool active = false;
    uint64_t span_pixels = 0;
    uint64_t depth_tests = 0;
    uint64_t depth_passes = 0;
#if ENABLE_RASTER_PROFILING
    uint64_t triangle_area_buckets[5] = {};
#endif
};

RasterCounters RASTER_COUNTERS;
thread_local RasterCounters* ACTIVE_RASTER_COUNTERS = nullptr;

// Setup profiling is intentionally coarse-grained: these counters are used to
// find the expensive loops before making any rendering changes.
struct SetupProfile {
    double render_list_ms = 0.0;
    double grid_ms = 0.0;
    double worker_setup_ms = 0.0;
    double worker_wait_ms = 0.0;
    double merge_ms = 0.0;
    uint64_t render_list_full_rebuilds = 0;
    uint64_t render_list_dirty_items = 0;
    uint64_t grid_rebuilds = 0;
    uint64_t grid_dirty_meshes = 0;
    uint64_t grid_unchanged_meshes = 0;
    uint64_t candidate_meshes = 0;
    uint64_t candidate_triangles = 0;
    uint64_t prepared_triangles = 0;
    uint64_t visible_triangles = 0;
    uint64_t band_assignments = 0;
};

SetupProfile SETUP_PROFILE;

class ThreadPool { 
public:
    ThreadPool(size_t numThreads) : stop(false), activeJobs(0) {
        for (size_t i = 0; i < numThreads; ++i) {
            workers.emplace_back([this]() {
                while (true) {
                    std::function<void()> job;

                    {
                        std::unique_lock<std::mutex> lock(mutex);
                        cv.wait(lock, [this]() {
                            return stop || !jobs.empty();
                        });

                        if (stop && jobs.empty())
                            return;

                        job = std::move(jobs.front());
                        jobs.pop();
                        ++activeJobs;
                    }

                    job();  // execute outside lock

                    {
                        std::unique_lock<std::mutex> lock(mutex);
                        --activeJobs;
                        if (jobs.empty() && activeJobs == 0)
                            doneCv.notify_all();
                    }
                }
            });
        }
    }

    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(mutex);
            stop = true;
        }
        cv.notify_all();
        for (auto& t : workers)
            t.join();
    }

    void enqueue(std::function<void()> job) {
        {
            std::unique_lock<std::mutex> lock(mutex);
            jobs.push(std::move(job));
        }
        cv.notify_one();
    }

    void wait() {
        std::unique_lock<std::mutex> lock(mutex);
        doneCv.wait(lock, [this]() {
            return jobs.empty() && activeJobs == 0;
        });
    }

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> jobs;

    std::mutex mutex;
    std::condition_variable cv;
    std::condition_variable doneCv;

    bool stop;
    size_t activeJobs;
};

ThreadPool pool(THREAD_COUNT);


















double FPS = 100.0;
double TARGETFPS = 100;
int FRAMECOUNT = 0;
double DELTATIME = 0.0;
std::chrono::high_resolution_clock::time_point LASTTIME;
std::chrono::high_resolution_clock::time_point LASTTIME_FRAME;


//#include <math.h>

// optionally use build command "-mwindows" to remove console (not currently used)

static const int WIDTH  = 800;
static const int HEIGHT = 800;
constexpr int RASTER_BAND_COUNT = 64;
constexpr int RASTER_BAND_HEIGHT = (HEIGHT + RASTER_BAND_COUNT - 1) / RASTER_BAND_COUNT;

static const double half_W = 0.5*WIDTH;
static const double half_H = 0.5*HEIGHT;




struct Button
{
	
	unsigned char pressed = 0;	//true in the first frame it is pressed
	unsigned char held = 0;		//true while is pressed
	unsigned char released = 0;	//true while is released
	unsigned char altWasDown = 0; //true if alt was down while pressed

	enum
	{
		A = 0,
		B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
		NR0, NR1, NR2, NR3, NR4, NR5, NR6, NR7, NR8, NR9,
		Space,
		Enter,
		Escape,
		Up,
		Down,
		Left,
		Right,
		Shift,
		BackSpace, //next line 
		Plus_Equal,
		Period_RightArrow,
		Minus_Underscore,
		Comma_LeftArrow,
		SemiColon,
		Question_BackSlash,
		Tilde,
		Quotes,
		Slash,
		SquareBracketsOpen,
		SquareBracketsClose,
		BUTTONS_COUNT, //
	};

	static constexpr int buttonValues[BUTTONS_COUNT] =
	{
		'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L',
		'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
		'0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
		VK_SPACE, VK_RETURN, VK_ESCAPE, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SHIFT,
		VK_BACK, VK_OEM_PLUS, VK_OEM_PERIOD, VK_OEM_MINUS, VK_OEM_COMMA, VK_OEM_1, VK_OEM_2, VK_OEM_3,
		VK_OEM_7, VK_OEM_5, VK_OEM_4, VK_OEM_6,
	};
    
    static constexpr const char* buttonNames[BUTTONS_COUNT] =
	{
		"A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L",
		"M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
		"0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
		"SPACE", "RETURN", "ESCAPE", "UP", "DOWN", "LEFT", "RIGHT", "SHIFT",
		"BACK", "OEM_PLUS", "OEM_PERIOD", "OEM_MINUS", "OEM_COMMA", "OEM_1", "OEM_2", "OEM_3",
		"OEM_7", "OEM_5", "OEM_4", "OEM_6",
	};


};


struct Input
{

	Button keyBoard[Button::BUTTONS_COUNT];

	int cursorX = 0;
	int cursorY = 0;

	Button lMouseButton = {};
	Button rMouseButton = {};

	char typedInput[20] = {};

	bool focused = false;
};


void processInputAfter(Input &input)
{
	for (int i = 0; i < Button::BUTTONS_COUNT; i++)
	{
		input.keyBoard[i].pressed = 0;
		input.keyBoard[i].released = 0;
		input.keyBoard[i].altWasDown = 0;
	}

	input.lMouseButton.altWasDown = 0;

	input.rMouseButton.altWasDown = 0;

	ZeroMemory(input.typedInput, sizeof(input.typedInput));
}

void resetInput(Input &input)
{
	input.lMouseButton = {};
	input.rMouseButton = {};

	ZeroMemory(input.keyBoard, sizeof(input.keyBoard));
	ZeroMemory(input.typedInput, sizeof(input.typedInput));
}

//newState == 1 means pressed else released
void processEventButton(Button &b, bool newState)
{
	if (newState)
	{
		if (!b.held)
		{
			b.pressed = true;
			b.held = true;
			b.released = false;
		}
	}
	else
	{
		b.held = false;
		b.released = true;
	}
}








struct MinMax{
    double min_x;
    double max_x;
    double min_y;
    double max_y;
};

struct Vec2 {
    int A;
    int B;
};

struct UV2 {
    double u = 0.0;
    double v = 0.0;
};

struct Vec3 {
    double x, y, z;
};

bool operator==(const Vec3& a, const Vec3& b) {
    return ((a.x == b.x) && (a.y == b.y) && (a.z==b.z));
};
Vec3 operator-(const Vec3& a, const Vec3& b) {
    return {(a.x-b.x),(a.y-b.y),(a.z-b.z)};
};
Vec3 operator+(const Vec3& a, const Vec3& b) {
    return {(a.x+b.x),(a.y+b.y),(a.z+b.z)};
};
Vec3 operator*(const Vec3& v, double s) {
    return {v.x * s, v.y * s, v.z * s};
}
double dot(const Vec3& a, const Vec3& b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}
Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y*b.z - a.z*b.y,
        a.z*b.x - a.x*b.z,
        a.x*b.y - a.y*b.x
    };
}
Vec3 normalize(Vec3 v) {
    double len = std::sqrt(dot(v, v));
    return {v.x / len, v.y / len, v.z / len};
}
Vec3 rotateAroundAxis(const Vec3& point, const Vec3& center, Vec3 axis, double angleDegrees) {
    axis = normalize(axis);

    double theta = angleDegrees * PI / 180.0;

    Vec3 diff = point - center;

    double c = std::cos(theta);
    double s = std::sin(theta);

    Vec3 rotated = (diff * c) + (cross(axis, diff) * s) + (axis * (dot(axis, diff) * (1.0 - c)));

    return center + rotated;
}




void get_lines(std::vector<int> &x_positions1, std::vector<int> &x_positions2, std::vector<int> &y_positions, 
    double &dm1, double &dm2, double &dm3, 
    int &starting_y, int &starting_x, 
    int &intermediate_y, int &intermediate_x,
    int &ending_y, int &ending_x,
    bool &cross){
    
    x_positions1.reserve(std::abs(ending_y-starting_y)+1);
    x_positions2.reserve(std::abs(ending_y-starting_y)+1);
    y_positions.reserve(std::abs(ending_y-starting_y)+1);
    
    double x_pos1 = starting_x;
    double x_pos2 = starting_x;
    for (int idy = starting_y; idy<intermediate_y; idy++){
        y_positions.emplace_back(idy);
        x_positions1.emplace_back((int)x_pos1);
        x_positions2.emplace_back((int)x_pos2);
        x_pos1+=dm1;
        x_pos2+=dm2;
    }
    x_pos2 = intermediate_x;
    for (int idy = intermediate_y; idy<ending_y; idy++){ //<ending fill convention exclude bottom
        y_positions.emplace_back(idy);
        x_positions1.emplace_back((int)x_pos1);
        x_positions2.emplace_back((int)x_pos2);
        x_pos1+=dm1;
        x_pos2+=dm3;
    }
    
    if (cross){
        std::swap(x_positions1,x_positions2);
    }
}

template <typename ScanlineFn>
void for_each_scanline(
    double dm1, double dm2, double dm3,
    int starting_y, int starting_x,
    int intermediate_y, int intermediate_x,
    int ending_y, int ending_x,
    bool cross,
    int row_lo, int row_hi,
    ScanlineFn&& scanline)
{
    double x_pos1 = starting_x;
    double x_pos2 = starting_x;

    for (int y = starting_y; y < intermediate_y; ++y) {
        int x1 = static_cast<int>(x_pos1);
        int x2 = static_cast<int>(x_pos2);
        if (cross) {
            std::swap(x1, x2);
        }
        if (y >= row_lo && y < row_hi) {
            scanline(y, x1, x2);
        }
        x_pos1 += dm1;
        x_pos2 += dm2;
    }

    x_pos2 = intermediate_x;
    for (int y = intermediate_y; y < ending_y; ++y) {
        int x1 = static_cast<int>(x_pos1);
        int x2 = static_cast<int>(x_pos2);
        if (cross) {
            std::swap(x1, x2);
        }
        if (y >= row_lo && y < row_hi) {
            scanline(y, x1, x2);
        }
        x_pos1 += dm1;
        x_pos2 += dm3;
    }
}





double max_depth = 1000;
double inv_max_depth = 1.0 / max_depth;

struct transparency_pixel{
    double accum_r = 0;
    double accum_g = 0;
    double accum_b = 0;
    double accum_w = 0;
    
    void calc_linear_streaming(double r, double g, double b, double a, double d){

        double w = a * std::max(0.0, 1.0 - d * inv_max_depth);
        accum_r = accum_r + r * w;
        accum_g = accum_g + g * w;
        accum_b = accum_b + b * w;
        accum_w = accum_w + w;
    };
    
    std::tuple<double,double,double> get_rgb(){
        if (accum_w == 0){
            return std::tuple(0, 0, 0);
        }
        double inv = 1.0 / accum_w;
        return std::tuple(std::round(accum_r*inv), std::round(accum_g*inv), std::round(accum_b*inv));
    };
};


struct WindowBuffer{
	uint32_t *colour_buffer = 0;
    double* z_buffer = nullptr;
    transparency_pixel *transparency_buffer = 0;
    
    
	int w = 0;
	int h = 0;
    int h2 = 0;
    
    void setH(int h_inp){
        h = h_inp;
        h2 = h-1;
    }
    
    void setW(int w_inp){
        w = w_inp;
    }
    
    inline bool depthPass(int idx, double z_distance){
#if ENABLE_RASTER_PROFILING
        if (RASTER_COUNTERS.active && ACTIVE_RASTER_COUNTERS != nullptr) {
            ++ACTIVE_RASTER_COUNTERS->depth_tests;
        }
#endif
        const bool passed = z_distance >= z_buffer[idx];
#if ENABLE_RASTER_PROFILING
        if (RASTER_COUNTERS.active && passed && ACTIVE_RASTER_COUNTERS != nullptr) {
            ++ACTIVE_RASTER_COUNTERS->depth_passes;
        }
#endif
        return passed;
    }
    
    void initialise_transparency() { //run every frame

        for (int pixel_loc = 0; pixel_loc < (w * h); pixel_loc++) {

            uint32_t packed = colour_buffer[pixel_loc];

            transparency_pixel& temp = transparency_buffer[pixel_loc];

            temp.accum_r = static_cast<double>((packed >> 16) & 0xFF);
            temp.accum_g = static_cast<double>((packed >> 8)  & 0xFF);
            temp.accum_b = static_cast<double>( packed        & 0xFF);
            temp.accum_w = 1;
        }
    }
    
    void render_transparency_buffer() { //run every frame after opaque shapes are rasterised

        for (int pixel_loc = 0; pixel_loc < (w * h); pixel_loc++) {
            
            transparency_pixel& temp = transparency_buffer[pixel_loc];
            
            double dr,dg,db;
            std::tie(dr,dg,db) = temp.get_rgb();
            
            int r = std::min(255.0,dr);
            int g = std::min(255.0,dg);
            int b = std::min(255.0,db);
            
            uint32_t packed = (0u << 24) | (r  << 16) | (g  << 8)  | (b);
            
            colour_buffer[pixel_loc] = packed;
        }
    }

    void drawAtSafe(double x, double y, double z_distance, int r, int g, int b){
        if (x >= w || y >= h || x < 0 || y < 0){
            return;
        }
        
        int z_buff_loc = x + (h2-y) * w;
        
        if (!depthPass(z_buff_loc,z_distance)){
            return;
        }
        uint32_t packed = (0u << 24) | (r  << 16) | (g  << 8)  | (b);
        colour_buffer[z_buff_loc] = packed;
        z_buffer[z_buff_loc] = z_distance;
        
    }
    
    void drawUI(double x, double y, int r, int g, int b){
        if (x >= w || y >= h || x < 0 || y < 0){
            return;
        }
        int y2 = h2-int(y);
        int x2 = int(x);
        int loc = x2 + y2 * w;
        uint32_t packed = (0u << 24) | (r  << 16) | (g  << 8)  | (b);
        colour_buffer[loc] = packed;
    }
    
    void batchDrawAtSafe(double x, double y, double z_distance,int r, int g, int b, double size_width, double size_height){
        if (size_width<=0 || size_height<=0){
            return;
        }
        
        if (x >= w || y >= h || (x+size_width) < 0 || (y+size_height) < 0){
            return;
        }

        int min_x = (int)std::max(0.0, x);
        int max_x = (int)std::min((double)(w - 1), x + size_width);
        if (min_x > max_x){
            return;
        }

        int min_y = (int)std::max(0.0, y);
        int max_y = (int)std::min((double)(h - 1), y + size_height);
        if (min_y > max_y){
            return;
        }

        uint32_t packed =
            (uint32_t(b)) |
            (uint32_t(g) << 8) |
            (uint32_t(r) << 16);
        
        for (int row_start = (h2 - max_y) * w; row_start <= (h2 - min_y) * w; row_start += w)
        {
            //int y2 = h2 - yy;
            //int row_start = y2 * w;

            int span_start = -1;
            int RS_SP;

            for (int xx = min_x; xx <= max_x; ++xx)
            {
                int idx = row_start + xx;
                
                if (depthPass(idx, z_distance))
                {
                    if (span_start == -1){
                        span_start = xx;
                    }
                }
                else
                {
                    if (span_start != -1){
                        int span_end = xx - 1;
                        int count = span_end - span_start + 1;
                        RS_SP = row_start + span_start;
                        uint32_t* ptr = colour_buffer + RS_SP;
                        double* ptr2 = z_buffer + RS_SP;
                        std::fill(ptr, ptr + count, packed);
                        std::fill(ptr2, ptr2 + count, z_distance);

                        span_start = -1;
                    }
                }
            }
            
            if (span_start != -1)
            {
                RS_SP = row_start + span_start;
                int count = max_x - span_start + 1;
                uint32_t* ptr = colour_buffer + RS_SP;
                double* ptr2 = z_buffer + RS_SP;
                std::fill(ptr, ptr + count, packed);
                std::fill(ptr2, ptr2 + count, z_distance);
            }
        }
    }

    void batchDrawAtPos(
        double x, double y, double z_distance,int r, int g, int b, double transparency, double size_width, double size_height,
        MinMax minmax
        ){
        
        uint32_t packed =
            (uint32_t(b)) |
            (uint32_t(g) << 8) |
            (uint32_t(r) << 16);
        
        for (int row_start = (h2 - minmax.max_y) * w; row_start <= (h2 - minmax.min_y) * w; row_start += w)
        {
            //int y2 = h2 - yy;
            //int row_start = y2 * w;

            int span_start = -1;
            int RS_SP;
            int idx = row_start + minmax.min_x; 
            for (int xx = minmax.min_x; xx <= minmax.max_x; ++xx, ++idx)
            {
                
                if (depthPass(idx, z_distance))
                {
                    if (span_start == -1){
                        span_start = xx;
                    }
                }
                else
                {
                    if (span_start != -1){
                        //int span_end = xx - 1;
                        int count = xx - span_start; //+1;
                        RS_SP = row_start + span_start;
                        uint32_t* ptr = colour_buffer + RS_SP;
                        double* ptr2 = z_buffer + RS_SP;
                        std::fill(ptr, ptr + count, packed);
                        std::fill(ptr2, ptr2 + count, z_distance);

                        span_start = -1;
                    }
                }
            }
            
            if (span_start != -1)
            {
                RS_SP = row_start + span_start;
                int count = minmax.max_x - span_start + 1;
                uint32_t* ptr = colour_buffer + RS_SP;
                double* ptr2 = z_buffer + RS_SP;
                std::fill(ptr, ptr + count, packed);
                std::fill(ptr2, ptr2 + count, z_distance);
            }
        }
    }
    
    void batchDrawAtPos_transparent(
        double x, double y, double z_distance,int r, int g, int b, double transparency,  double size_width, double size_height,
        MinMax minmax
        ){
        
        for (int row_start = (h2 - minmax.max_y) * w; row_start <= (h2 - minmax.min_y) * w; row_start += w)
        {
            //int y2 = h2 - yy;
            //int row_start = y2 * w;

            int span_start = -1;
            int RS_SP;
            int idx = row_start + minmax.min_x; 
            for (int xx = minmax.min_x; xx <= minmax.max_x; ++xx, ++idx)
            {
                
                if (depthPass(idx, z_distance))
                {
                    if (span_start == -1){
                        span_start = xx;
                    }
                }
                else
                {
                    if (span_start != -1){
                        //int span_end = xx - 1;
                        int count = xx - span_start; //+1;
                        RS_SP = row_start + span_start;
                        for (int RS = RS_SP;RS<(RS_SP+count);RS++){
                            transparency_buffer[RS].calc_linear_streaming(r,g,b,transparency,z_distance);
                        }

                        span_start = -1;
                    }
                }
            }
            
            if (span_start != -1)
            {
                RS_SP = row_start + span_start;
                int count = minmax.max_x - span_start + 1;
                for (int RS = RS_SP;RS<(RS_SP+count);RS++){
                    transparency_buffer[RS].calc_linear_streaming(r,g,b,transparency,z_distance);
                }
            }
        }
    }
    
    
    void quickDraw(
        double x, double y, double z_distance,int r, int g, int b, double transparency, double size_width, double size_height,
        MinMax minmax
        ){ //for drawing 1*1 or 2*2 pixels
        
        uint32_t packed =
            (uint32_t(b)) |
            (uint32_t(g) << 8) |
            (uint32_t(r) << 16);
        
        int idp1 = (h2 - minmax.min_y) * w + minmax.min_x;
        
        
        if (depthPass(idp1, z_distance)){
            z_buffer[idp1] = z_distance;
            colour_buffer[idp1] = packed;
        }
        
        if (size_height<=1){return;}
        
        int imaxy = (minmax.max_y>minmax.min_y)*w;
        int imaxx = (minmax.max_x>minmax.min_x);
        int idp2 = idp1 + imaxx;
        int idp3 = idp1 - imaxy;
        int idp4 = idp3 + imaxx;
        
        if (imaxx && depthPass(idp2, z_distance)){
            z_buffer[idp2] = z_distance;
            colour_buffer[idp2] = packed;
        }
        if (imaxy && depthPass(idp3, z_distance)){
            z_buffer[idp3] = z_distance;
            colour_buffer[idp3] = packed;
        }
        if (imaxx && depthPass(idp4, z_distance)){
            z_buffer[idp4] = z_distance;
            colour_buffer[idp4] = packed;
        }
        
        
    }
    
    void quickDraw_transparent(
        double x, double y, double z_distance,int r, int g, int b, double transparency, double size_width, double size_height,
        MinMax minmax
        ){ //for drawing 1*1 or 2*2 pixels transparent
        
        int idp1 = (h2 - minmax.min_y) * w + minmax.min_x;
        
        
        if (depthPass(idp1, z_distance)){
            transparency_buffer[idp1].calc_linear_streaming(r,g,b,transparency,z_distance);
        }
        
        if (size_height<=1){return;}
        
        int imaxy = (minmax.max_y>minmax.min_y)*w;
        int imaxx = (minmax.max_x>minmax.min_x);
        int idp2 = idp1 + imaxx;
        int idp3 = idp1 - imaxy;
        int idp4 = idp3 + imaxx;
        
        if (imaxx && depthPass(idp2, z_distance)){
            transparency_buffer[idp2].calc_linear_streaming(r,g,b,transparency,z_distance);
        }
        if (imaxy && depthPass(idp3, z_distance)){
            transparency_buffer[idp3].calc_linear_streaming(r,g,b,transparency,z_distance);
        }
        if (imaxx && depthPass(idp4, z_distance)){
            transparency_buffer[idp4].calc_linear_streaming(r,g,b,transparency,z_distance);
        }
    }
    
    void drawLineAtSafe(std::vector<int> xs, std::vector<int> ys, std::vector<double> zs, std::vector<uint32_t> colours){
        
        /*
        std::cout<<"\nx : ";
        for(int xp : xs){
            std::cout<<xp<<" ";
        }
        std::cout<<"\ny:  ";
        for(int yp : ys){
            std::cout<<yp<<" ";
        }*/
        
        
        /*std::cout<<"\n ";
        for(double zp : zs){
            std::cout<<zp<<" ";
        }
        std::cout<<"\n ";
        for(uint32_t col : colours){
            std::cout<<col<<" ";
        }
        std::cout<<"\n ";
        */
        //std::cout<<"\n++";
        
        int count = int(xs.size());
        if (count == 0) return;
        
        for (int id = 0; id <= count-1; id++) {
            
            if(xs[id] < 0 || xs[id] >= WIDTH || ys[id] < 0 || ys[id] >= HEIGHT){
                continue;} // skip invalid points

            int idp = xs[id] + (h2 - ys[id]) * w;
            if (depthPass(idp, zs[id])) {
                z_buffer[idp] = zs[id];
                colour_buffer[idp] = colours[id];
            }
        }
    }
    
    void drawLineQuick(std::vector<int> xs, std::vector<int> ys, std::vector<double> zs, std::vector<uint32_t> colours){
        std::vector<Vec2> col_pxs;
        col_pxs.reserve(zs.size());
        for (int id = 0; id<int(xs.size());id++){            
            int idp = xs[id] + (h2-ys[id])*w;
            double& zb = z_buffer[idp];
            if (zs[id]>zb){
                zb = zs[id];
                col_pxs.push_back({idp,id});
            }
        }
        
        for (Vec2 & c: col_pxs){
            colour_buffer[c.A] = colours[c.B];
        }
    }
    
    
    //transparency_buffer[idx].calc_linear_streaming(red,green,blue,transparency,z);

    void drawTriangle(
        double &dm1, double &dm2, double &dm3, 
        int &starting_y, int &starting_x, 
        int &intermediate_y, int &intermediate_x,
        int &ending_y, int &ending_x,
        bool &cross,
        int row_lo, int row_hi,
        Vec3 A, uint32_t col1, double transparencyA,
        Vec3 B, uint32_t col2, double transparencyB,
        Vec3 C, uint32_t col3, double transparencyC)
    {
        // Use edge functions for opaque triangle coverage. The old scanline
        // path independently rounded the two triangles sharing a quad edge,
        // which could leave a diagonal hole. Including the shared boundary
        // here is intentional; depth testing resolves the resulting overlap.
        const double signed_area =
            (B.x - A.x) * (C.y - A.y) -
            (B.y - A.y) * (C.x - A.x);
        if (signed_area == 0.0) {
            return;
        }

        const int min_x = std::max(
            0, static_cast<int>(std::floor(std::min({A.x, B.x, C.x}))));
        const int max_x = std::min(
            WIDTH - 1, static_cast<int>(std::ceil(std::max({A.x, B.x, C.x}))));
        const int min_y = std::max(
            row_lo, static_cast<int>(std::floor(std::min({A.y, B.y, C.y}))));
        const int max_y = std::min(
            row_hi - 1, static_cast<int>(std::ceil(std::max({A.y, B.y, C.y}))));
        if (min_x > max_x || min_y > max_y) {
            return;
        }

        const int edge_r1 = (col1 >> 16) & 0xff;
        const int edge_g1 = (col1 >> 8) & 0xff;
        const int edge_b1 = col1 & 0xff;
        const int edge_r2 = (col2 >> 16) & 0xff;
        const int edge_g2 = (col2 >> 8) & 0xff;
        const int edge_b2 = col2 & 0xff;
        const int edge_r3 = (col3 >> 16) & 0xff;
        const int edge_g3 = (col3 >> 8) & 0xff;
        const int edge_b3 = col3 & 0xff;
        const bool edge_flat_colour = col1 == col2 && col1 == col3;
        const double inv_area = 1.0 / signed_area;
        const double edge_ab = std::hypot(B.x - A.x, B.y - A.y);
        const double edge_bc = std::hypot(C.x - B.x, C.y - B.y);
        const double edge_ca = std::hypot(A.x - C.x, A.y - C.y);
        // Conservative half-pixel coverage bias. Edge-function values are
        // edge length times distance, so this expands each edge by at most
        // half a pixel and prevents cracks between shared edges.
        const double epsilon = 0.5 * std::max({edge_ab, edge_bc, edge_ca});

        auto edge = [](const Vec3& p, const Vec3& q, double x, double y) {
            return (q.x - p.x) * (y - p.y) -
                   (q.y - p.y) * (x - p.x);
        };

        for (int y = min_y; y <= max_y; ++y) {
            const int screen_y = h2 - y;
            if (screen_y < 0 || screen_y >= HEIGHT) {
                continue;
            }
            for (int x = min_x; x <= max_x; ++x) {
                // Screen vertices are stored at integer pixel coordinates in
                // this renderer, so sample at that same coordinate convention.
                const double sample_x = x;
                const double sample_y = y;
                const double e0 = edge(B, C, sample_x, sample_y);
                const double e1 = edge(C, A, sample_x, sample_y);
                const double e2 = edge(A, B, sample_x, sample_y);
                const bool inside = signed_area > 0.0
                    ? e0 >= -epsilon && e1 >= -epsilon && e2 >= -epsilon
                    : e0 <= epsilon && e1 <= epsilon && e2 <= epsilon;
                if (!inside) {
                    continue;
                }

                const double bary_a = e0 * inv_area;
                const double bary_b = e1 * inv_area;
                const double bary_c = e2 * inv_area;
                const double z = bary_a * A.z + bary_b * B.z + bary_c * C.z;
                const int index = screen_y * w + x;
                if (!depthPass(index, z)) {
                    continue;
                }
                z_buffer[index] = z;
                if (edge_flat_colour) {
                    colour_buffer[index] = col1;
                } else {
                    const int red = static_cast<int>(
                        bary_a * edge_r1 + bary_b * edge_r2 + bary_c * edge_r3);
                    const int green = static_cast<int>(
                        bary_a * edge_g1 + bary_b * edge_g2 + bary_c * edge_g3);
                    const int blue = static_cast<int>(
                        bary_a * edge_b1 + bary_b * edge_b2 + bary_c * edge_b3);
                    colour_buffer[index] =
                        static_cast<uint32_t>(blue) |
                        (static_cast<uint32_t>(green) << 8) |
                        (static_cast<uint32_t>(red) << 16);
                }
            }
        }
        return;

        double bycy = (B.y-C.y);
        double aycy = (A.y-C.y);
        double axcx = (A.x-C.x);
        double bxcx = (B.x-C.x);
        double cyay = -aycy;
        double cxbx = -bxcx;
        
        
        double det = (axcx*bycy-bxcx*aycy);
        if (det == 0.0) {
            return;
        }
        
        int r1 = (col1 >> 16) & 0xff; // red
        int g1 = (col1 >> 8) & 0xff; // green
        int b1 = col1  & 0xff; // blue
        
        int r2 = (col2 >> 16) & 0xff;
        int g2 = (col2 >> 8) & 0xff;
        int b2 = col2  & 0xff;
        
        int r3 = (col3 >> 16) & 0xff;
        int g3 = (col3 >> 8) & 0xff;
        int b3 = col3  & 0xff;
        const bool flat_colour = col1 == col2 && col1 == col3;
        
        double part1 = bycy/det;
        double part1B = bycy;
        int part2 = cxbx;
        
        double part3 = cyay/det;
        double part3B = cyay;
        int part4 = axcx;
        
        double red_xchange = flat_colour ? 0.0 : part1*(r1 - r3) + part3*(r2 - r3);
        double blue_xchange = flat_colour ? 0.0 : part1*(b1 - b3) + part3*(b2 - b3);
        double green_xchange = flat_colour ? 0.0 : part1*(g1 - g3) + part3*(g2 - g3);
        double z_xchange = part1*(A.z - C.z) + part3*(B.z - C.z);

#if ENABLE_RASTER_PROFILING
        if (RASTER_COUNTERS.active && ACTIVE_RASTER_COUNTERS != nullptr) {
            const double area = std::abs(
                (B.x - A.x) * (C.y - A.y) -
                (B.y - A.y) * (C.x - A.x)) * 0.5;
            const int area_bucket = area < 4.0 ? 0
                : area < 16.0 ? 1
                : area < 64.0 ? 2
                : area < 256.0 ? 3 : 4;
            ++ACTIVE_RASTER_COUNTERS->triangle_area_buckets[area_bucket];
        }
#endif

        for_each_scanline(dm1, dm2, dm3,
            starting_y, starting_x,
            intermediate_y, intermediate_x,
            ending_y, ending_x,
            cross,
            row_lo, row_hi,
            [&](int y, int xStart, int xEnd)
        {
            int screenY = h2 - y;
            if ((screenY<0)||(screenY>=HEIGHT)){
                return;
            }
            xStart = std::max(0, xStart);
            xEnd = std::min(WIDTH, xEnd);
            if (xStart >= xEnd) {
                return;
            }
            int ypos = screenY * w;

#if ENABLE_RASTER_PROFILING
            if (RASTER_COUNTERS.active && ACTIVE_RASTER_COUNTERS != nullptr) {
                const int clipped_start = std::max(0, xStart);
                const int clipped_end = std::min(WIDTH, xEnd);
                if (clipped_end > clipped_start) {
                    ACTIVE_RASTER_COUNTERS->span_pixels += clipped_end - clipped_start;
                }
            }
#endif
            
            
            int part2B = part2*(y-C.y);
            int part4B = part4*(y-C.y);
            int xpartB = (xStart-C.x);
            
            double part1dir = (part1B*xpartB+part2B)/det;
            double part3dir = (part3B*xpartB+part4B)/det;
            double u3partdir = (1-part1dir-part3dir);
            
            double redstart = flat_colour ? 0.0 : part1dir*r1 + part3dir*r2 + u3partdir*r3;
            double bluestart = flat_colour ? 0.0 : part1dir*b1 + part3dir*b2 + u3partdir*b3;
            double greenstart = flat_colour ? 0.0 : part1dir*g1 + part3dir*g2 + u3partdir*g3;
            double zstart = part1dir*A.z + part3dir*B.z + u3partdir*C.z;
            double z = zstart;
            int idx;
            for (int x = xStart; x < xEnd; x++) //left edge inclusive, right edge exclusive
            {
                
                z = zstart;
                idx = ypos + x;
                if (depthPass(idx, z))
                {
                    z_buffer[idx] = z;
                    if (flat_colour) {
                        colour_buffer[idx] = col1;
                    } else {
                        const int red = static_cast<int>(redstart);
                        const int blue = static_cast<int>(bluestart);
                        const int green = static_cast<int>(greenstart);
                        colour_buffer[idx] =
                            (uint32_t(blue)) |
                            (uint32_t(green) << 8) |
                            (uint32_t(red) << 16);
                    }
                }
                if (!flat_colour) {
                    redstart+=red_xchange;
                    bluestart+=blue_xchange;
                    greenstart+=green_xchange;
                }
                zstart+=z_xchange;
            }
        });
    }

    void drawTriangle_textured(
        double &dm1, double &dm2, double &dm3,
        int &starting_y, int &starting_x,
        int &intermediate_y, int &intermediate_x,
        int &ending_y, int &ending_x,
        bool &cross,
        int row_lo, int row_hi,
        Vec3 A, UV2 uvA,
        Vec3 B, UV2 uvB,
        Vec3 C, UV2 uvC,
        Graphics::TextureId texture_id,
        Graphics::TextureAddressMode address_u,
        Graphics::TextureAddressMode address_v)
    {
        const double bycy = B.y - C.y;
        const double aycy = A.y - C.y;
        const double axcx = A.x - C.x;
        const double bxcx = B.x - C.x;
        const double cyay = -aycy;
        const double cxbx = -bxcx;
        const double det = axcx * bycy - bxcx * aycy;
        if (det == 0.0) {
            return;
        }

        const double part1 = bycy / det;
        const double part1B = bycy;
        const double part2 = cxbx;
        const double part3 = cyay / det;
        const double part3B = cyay;
        const double part4 = axcx;
        const double uozA = uvA.u * A.z;
        const double vozA = uvA.v * A.z;
        const double uozB = uvB.u * B.z;
        const double vozB = uvB.v * B.z;
        const double uozC = uvC.u * C.z;
        const double vozC = uvC.v * C.z;
        const double uoz_xchange = part1 * (uozA - uozC) + part3 * (uozB - uozC);
        const double voz_xchange = part1 * (vozA - vozC) + part3 * (vozB - vozC);
        const double z_xchange = part1 * (A.z - C.z) + part3 * (B.z - C.z);

        for_each_scanline(dm1, dm2, dm3,
            starting_y, starting_x,
            intermediate_y, intermediate_x,
            ending_y, ending_x,
            cross,
            row_lo, row_hi,
            [&](int y, int xStart, int xEnd)
        {
            const int screenY = h2 - y;
            if (screenY < 0 || screenY >= HEIGHT) {
                return;
            }

            const int part2B = static_cast<int>(part2 * (y - C.y));
            const int part4B = static_cast<int>(part4 * (y - C.y));
            const int xpartB = static_cast<int>(xStart - C.x);
            const double baryA = (part1B * xpartB + part2B) / det;
            const double baryB = (part3B * xpartB + part4B) / det;
            const double baryC = 1.0 - baryA - baryB;
            double uoz = baryA * uozA + baryB * uozB + baryC * uozC;
            double voz = baryA * vozA + baryB * vozB + baryC * vozC;
            double z = baryA * A.z + baryB * B.z + baryC * C.z;
            const double uoz_step = uoz_xchange;
            const double voz_step = voz_xchange;
            const double z_step = z_xchange;
            const int row = screenY * w;

            for (int x = xStart; x < xEnd; ++x) {
                    if (x >= 0 && x < WIDTH && z > 0.0 &&
                        depthPass(row + x, z)) {
                        const double inv_z = 1.0 / z;
                        uint32_t rgb = 0;
                        double alpha = 1.0;
                        if (Graphics::sample_texture(
                                texture_id, uoz * inv_z, voz * inv_z,
                                address_u, address_v, rgb, alpha)) {
                            colour_buffer[row + x] = rgb;
                            z_buffer[row + x] = z;
                        }
                }
                uoz += uoz_step;
                voz += voz_step;
                z += z_step;
            }
        });
    }

    void drawTriangle_transparent(
        double &dm1, double &dm2, double &dm3, 
        int &starting_y, int &starting_x, 
        int &intermediate_y, int &intermediate_x,
        int &ending_y, int &ending_x,
        bool &cross,
        int row_lo, int row_hi,
        Vec3 A, uint32_t col1, double transparencyA,
        Vec3 B, uint32_t col2, double transparencyB,
        Vec3 C, uint32_t col3, double transparencyC)
    {
        static thread_local std::vector<int> xs1;
        static thread_local std::vector<int> xs2;
        static thread_local std::vector<int> ys;
        xs1.clear();
        xs2.clear();
        ys.clear();
        get_lines(xs1,xs2,ys, dm1, dm2, dm3, starting_y, starting_x, intermediate_y, intermediate_x, ending_y, ending_x, cross);
        
        double bycy = (B.y-C.y);
        double aycy = (A.y-C.y);
        double axcx = (A.x-C.x);
        double bxcx = (B.x-C.x);
        double cyay = -aycy;
        double cxbx = -bxcx;
        
        
        double det = (axcx*bycy-bxcx*aycy);
        
        int r1 = (col1 >> 16) & 0xff; // red
        int g1 = (col1 >> 8) & 0xff; // green
        int b1 = col1  & 0xff; // blue
        double a1 = transparencyA;
        
        int r2 = (col2 >> 16) & 0xff;
        int g2 = (col2 >> 8) & 0xff;
        int b2 = col2  & 0xff;
        double a2 = transparencyB;
        
        int r3 = (col3 >> 16) & 0xff;
        int g3 = (col3 >> 8) & 0xff;
        int b3 = col3  & 0xff;
        double a3 = transparencyC;
        
        double part1 = 0;
        if (det!=0){part1 = bycy/det;}
        double part1B = bycy;
        int part2 = cxbx;
        
        double part3 = 0;
        if (det!=0){part3 = cyay/det;}
        double part3B = cyay;
        int part4 = axcx;
        
        double red_xchange = part1*(r1 - r3) + part3*(r2 - r3);
        double blue_xchange = part1*(b1 - b3) + part3*(b2 - b3);
        double green_xchange = part1*(g1 - g3) + part3*(g2 - g3);
        double trans_xchange = part1*(a1 - a3) + part3*(a2 - a3);
        double z_xchange = part1*(A.z - C.z) + part3*(B.z - C.z);
        
        for (int id = 0; id < (int)ys.size(); id++)
        {
            int y = ys[id];
            int screenY = h2 - y;
            if (y < row_lo || y >= row_hi || (screenY<0)||(screenY>=WIDTH)){
                continue;
            }
            int ypos = screenY * w;

            int xStart = xs1[id];
            int xEnd   = xs2[id];
            
            
            int part2B = part2*(y-C.y);
            int part4B = part4*(y-C.y);
            int xpartB = (xStart-C.x);
            
            double part1dir = (part1B*xpartB+part2B)/det;
            double part3dir = (part3B*xpartB+part4B)/det;
            double u3partdir = (1-part1dir-part3dir);
            
            double redstart = part1dir*r1 + part3dir*r2 + u3partdir*r3;
            int red = redstart;
            
            double bluestart = part1dir*b1 + part3dir*b2 + u3partdir*b3;
            int blue = bluestart;
            
            double greenstart = part1dir*g1 + part3dir*g2 + u3partdir*g3;
            int green = greenstart;
            
            double transstart = part1dir*a1 + part3dir*a2 + u3partdir*a3;
            double trans = transstart;
            
            double zstart = part1dir*A.z + part3dir*B.z + u3partdir*C.z;
            double z = zstart;
            int idx;
            for (int x = xStart; x < xEnd; x++) //left edge inclusive, right edge exclusive
            {
                
                redstart+=red_xchange;
                bluestart+=blue_xchange;
                greenstart+=green_xchange;
                transstart+=trans_xchange;
                zstart+=z_xchange;
                if (x<0){
                    continue;
                }
                if (x>=WIDTH){
                    break;
                };
                red = redstart;
                blue = bluestart;
                green = greenstart;
                trans = transstart;
                z = zstart;
                idx = ypos + x;
                if (depthPass(idx, z))
                {
                    transparency_buffer[idx].calc_linear_streaming(red,green,blue,trans,z);
                }
            }
        }
    }
    
    
    void drawTriangle_unfilled(
        double &dm1, double &dm2, double &dm3, 
        int &starting_y, int &starting_x, 
        int &intermediate_y, int &intermediate_x,
        int &ending_y, int &ending_x,
        bool &cross,
        int row_lo, int row_hi,
        Vec3 A, uint32_t col1, double transparencyA,
        Vec3 B, uint32_t col2, double transparencyB,
        Vec3 C, uint32_t col3, double transparencyC)
    {
        static thread_local std::vector<int> xs1;
        static thread_local std::vector<int> xs2;
        static thread_local std::vector<int> ys;
        xs1.clear();
        xs2.clear();
        ys.clear();
        get_lines(xs1,xs2,ys, dm1, dm2, dm3, starting_y, starting_x, intermediate_y, intermediate_x, ending_y, ending_x, cross);
        
        double bycy = (B.y-C.y);
        double aycy = (A.y-C.y);
        double axcx = (A.x-C.x);
        double bxcx = (B.x-C.x);
        double cyay = -aycy;
        double cxbx = -bxcx;
        
        
        double det = (axcx*bycy-bxcx*aycy);
        if (det == 0.0) {
            return;
        }
        
        int r1 = (col1 >> 16) & 0xff; // red
        int g1 = (col1 >> 8) & 0xff; // green
        int b1 = col1  & 0xff; // blue
        
        int r2 = (col2 >> 16) & 0xff;
        int g2 = (col2 >> 8) & 0xff;
        int b2 = col2  & 0xff;
        
        int r3 = (col3 >> 16) & 0xff;
        int g3 = (col3 >> 8) & 0xff;
        int b3 = col3  & 0xff;
        
        double part1 = bycy/det;
        double part1B = bycy;
        int part2 = cxbx;
        
        double part3 = cyay/det;
        double part3B = cyay;
        int part4 = axcx;
        
        double red_xchange = part1*(r1 - r3) + part3*(r2 - r3);
        double blue_xchange = part1*(b1 - b3) + part3*(b2 - b3);
        double green_xchange = part1*(g1 - g3) + part3*(g2 - g3);
        double z_xchange = part1*(A.z - C.z) + part3*(B.z - C.z);
        
        for (int id = 0; id < (int)ys.size(); id++)
        {
            int y = ys[id];
            int screenY = h2 - y;
            if (y < row_lo || y >= row_hi || (screenY<0)||(screenY>=HEIGHT)){
                continue;
            }
            int ypos = screenY * w;

            int xStart = std::max(0, xs1[id]);
            int xEnd   = std::min(WIDTH, xs2[id]);
            if (xStart >= xEnd) {
                continue;
            }
            
            
            int part2B = part2*(y-C.y);
            int part4B = part4*(y-C.y);
            int xpartB = (xStart-C.x);
            
            double part1dir = (part1B*xpartB+part2B)/det;
            double part3dir = (part3B*xpartB+part4B)/det;
            double u3partdir = (1-part1dir-part3dir);
            
            double redstart = part1dir*r1 + part3dir*r2 + u3partdir*r3;
            int red = redstart;
            
            double bluestart = part1dir*b1 + part3dir*b2 + u3partdir*b3;
            int blue = bluestart;
            
            double greenstart = part1dir*g1 + part3dir*g2 + u3partdir*g3;
            int green = greenstart;
            
            double zstart = part1dir*A.z + part3dir*B.z + u3partdir*C.z;
            double z = zstart;
            int idx;
            for (int x = xStart; x < xEnd; x++) //left edge inclusive, right edge exclusive
            {                
                red = redstart;
                blue = bluestart;
                green = greenstart;
                z = zstart;
                idx = ypos + x;
                if (depthPass(idx, z))
                {
                    if (x==xStart || x==(xEnd-1)){
                        z_buffer[idx] = z;
                        colour_buffer[idx] = 
                            (uint32_t(blue)) |
                            (uint32_t(green) << 8) |
                            (uint32_t(red) << 16);
                    }
                }
                redstart+=red_xchange;
                bluestart+=blue_xchange;
                greenstart+=green_xchange;
                zstart+=z_xchange;
            }
        }
    }
    
    void clear(int r = 0, int g = 0, int b = 0){
        
        int pixelCount = h * w;

        uint32_t color =
            (uint32_t(b)) |
            (uint32_t(g) << 8) |
            (uint32_t(r) << 16) |
            (0u << 24);
        
        std::fill(colour_buffer, colour_buffer + pixelCount, color);
        std::fill(z_buffer, z_buffer + pixelCount, 0);
	}
};
WindowBuffer WINDOWBUFFER;
bool DEBUG_UI_ENABLED = true;
static BITMAPINFO bitmapInfo;

struct WindowData{
    bool running = true;
    Input input;
};
WindowData WINDOWDATA;
HWND GRAPHICS_WINDOW = nullptr;



inline Vec3 lerp_vec(const Vec3& a, const Vec3& b, double t){
    return {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.z + (b.z - a.z) * t
    };
}

inline int lerp_val(const int& a, const int& b, double t){
    return a + (b - a) * t;
}



struct Mat3 {
    double m[9]; // single vector matrix of 3*3
};

struct Quaternion {
    double w, x, y, z;

    static Quaternion identity() {
        return {1, 0, 0, 0};
    }

    Quaternion normalized() const {
        double mag = sqrt(w*w + x*x + y*y + z*z);
        return {w/mag, x/mag, y/mag, z/mag};
    }
};

Quaternion operator*(const Quaternion& a, const Quaternion& b) {
    return {
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z,
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w
    };
}

Quaternion fromAxisAngle(Vec3 axis, double angle) {
    double half = angle * 0.5;
    double s = sin(half);
    
    Quaternion Q1 = {cos(half),axis.x * s,axis.y * s,axis.z * s};
    Q1 = Q1.normalized();
    
    return Q1;
}

Quaternion inverse(const Quaternion& q) {
    return {q.w, -q.x, -q.y, -q.z};
}

Vec3 rotateVec(const Quaternion& q, const Vec3& v) {
    Quaternion p = {0, v.x, v.y, v.z};
    Quaternion qInv = {q.w, -q.x, -q.y, -q.z};

    Quaternion r = q * p * qInv;
    return {r.x, r.y, r.z};
}
double Vec3distance_circle(const Vec3 &a, const Vec3 &b) {
    return std::sqrt((a.x - b.x)*(a.x - b.x) +
                     (a.y - b.y)*(a.y - b.y) +
                     (a.z - b.z)*(a.z - b.z));
}



Mat3 buildViewRotationMatrix(const Quaternion& q) {
    // Inverse quaternion (camera uses inverse rotation)
    double w =  q.w;
    double x = -q.x;
    double y = -q.y;
    double z = -q.z;

    Mat3 R;

    R.m[0] = 1 - 2*y*y - 2*z*z;
    R.m[1] = 2*x*y - 2*z*w;
    R.m[2] = 2*x*z + 2*y*w;

    R.m[3] = 2*x*y + 2*z*w;
    R.m[4] = 1 - 2*x*x - 2*z*z;
    R.m[5] = 2*y*z - 2*x*w;

    R.m[6] = 2*x*z - 2*y*w;
    R.m[7] = 2*y*z + 2*x*w;
    R.m[8] = 1 - 2*x*x - 2*y*y;

    return R;
}








extern uint64_t camera_projection_revision;

struct Camera3D{
    Vec3 position {0, 0, 0};
    Vec3 debug_rotation {0, 0, 0};
    Quaternion orientation = Quaternion::identity();
    
    Mat3 viewRot;
    
    double fov = 1;
    double f = 1.0 / tan(fov * 0.5);
    int lens = 1; //0 = orthographic, 1 = normal3D
    double nearPlane = 0.005;
    
    double moveSpeed = 0.01;
    double rotateSpeed = 0.03;
    
    void move(const Vec3& localDir, double step) {
        Vec3 worldDir = rotateVec(orientation, localDir);
        position.x += worldDir.x * step;
        position.y += worldDir.y * step;
        position.z += worldDir.z * step;
        ++camera_projection_revision;
    }
    
    void forward(double step)  { move({0, 0, 1}, step); }
    void backward(double step) { move({0, 0,-1}, step); }
    void left(double step)     { move({-1,0, 0}, step); }
    void right(double step)    { move({1, 0, 0}, step); }
    void up(double step)       { move({0, 1, 0}, step); }
    void down(double step)     { move({0,-1, 0}, step); }
    
    void pitch(double angle) {
        Quaternion q = fromAxisAngle({1,0,0}, -angle); //negative due to screen flip
        orientation = (orientation * q).normalized();
        debug_rotation.x += angle;
        ++camera_projection_revision;
    }

    void yaw(double angle) {
        Quaternion q = fromAxisAngle({0,1,0}, angle);
        orientation = (orientation * q).normalized();
        debug_rotation.y += angle;
        ++camera_projection_revision;
    }

    void roll(double angle) {
        Quaternion q = fromAxisAngle({0,0,1}, angle);
        orientation = (orientation * q).normalized();
        debug_rotation.z += angle;
        ++camera_projection_revision;
    }
    
    void rotate(int direction, double angle){
        if (direction == 0){ //pitch up
            pitch(angle);
        }
        if (direction == 1){ //pitch down
            pitch(-angle);
        }
        if (direction == 2){ //yaw left
            yaw(-angle);
        }
        if (direction == 3){ //yaw right
            yaw(angle);
        }
        if (direction == 4){ //roll left
            roll(-angle);
        }
        if (direction == 5){ //roll right
            roll(angle);
        }
    }
    
    Vec3 worldToCamera(const Vec3& p) const {
        // translate into camera origin
        Vec3 rel {
            p.x - position.x,
            p.y - position.y,
            p.z - position.z
        };

        // inverse camera rotation
        Quaternion qInv {
            orientation.w,
            -orientation.x,
            -orientation.y,
            -orientation.z
        };

        return rotateVec(qInv, rel);
    }
    
    
};
Camera3D CAMERA3D;
uint64_t camera_projection_revision = 0;


Vec3 worldToCameraMatrix(
    const Vec3& worldPoint,
    const Vec3& cameraPosition,
    const Mat3& viewRot)
{
    
    //Vec3 rel = worldPoint - cameraPosition; potential SIMD
    //Vec3 cam = viewRot * rel;
    
    Vec3 rel {
        worldPoint.x - cameraPosition.x,
        worldPoint.y - cameraPosition.y,
        worldPoint.z - cameraPosition.z
    };
    
    Vec3 cam;

    cam.x = rel.x * viewRot.m[0] +
            rel.y * viewRot.m[1] +
            rel.z * viewRot.m[2];

    cam.y = rel.x * viewRot.m[3] +
            rel.y * viewRot.m[4] +
            rel.z * viewRot.m[5];

    cam.z = rel.x * viewRot.m[6] +
            rel.y * viewRot.m[7] +
            rel.z * viewRot.m[8];

    return cam;
}


struct Point3D{
    uint32_t ID;
    double x = 0; //-1,-1 = top left of screen
    double y = 0;
    double z = 1;  
    
    double size = 0.05;
    
    int r = 0;
    int g = 0;
    int b = 0;
    double a = 1;
    double u = 0.0;
    double v = 0.0;
    
    Vec3 cam;
    int screenX_centre;
    int screenY_centre;
    double z_depth;
    double sizePixels;
    
    MinMax minmax;
    
    bool visible;
    uint32_t col;
    
    bool no_resize = false;
    
    void load_render(bool fixed=false){
        double psize;
        if (fixed){
            psize = 0.02;
        }else{
            psize = size;
        }
        cam = worldToCameraMatrix(
            { x, y, z },
            CAMERA3D.position,
            CAMERA3D.viewRot
        );
        
        if (cam.z>10000 || cam.z<=CAMERA3D.nearPlane){
            visible = false;
            return;
        }
        
        double fz = CAMERA3D.f/cam.z;
        if (CAMERA3D.lens == 0){
            sizePixels = psize * WIDTH / 20;
        }else{
            cam.x = cam.x * fz;
            cam.y = cam.y * fz;
            if (no_resize || fixed){
                sizePixels = psize * WIDTH / 20;
            }else{
                sizePixels = psize * WIDTH * (fz / 20);
            }
        }
        
        sizePixels++;
        
        screenX_centre = (cam.x + 1.0) * half_W-sizePixels * 0.5;
        screenY_centre = (cam.y + 1.0) * half_H-sizePixels * 0.5;
        z_depth = 1/cam.z;
        
        
        
        if (screenX_centre >= WINDOWBUFFER.w || screenY_centre >= WINDOWBUFFER.h || (screenX_centre+sizePixels) < 0 || (screenY_centre+sizePixels) < 0){
            visible = false;
            return;
        }
        
        minmax.min_x = std::max(0, screenX_centre-(int)sizePixels);
        minmax.max_x = std::min((WINDOWBUFFER.w - 1), screenX_centre + (int)sizePixels);
        if (minmax.min_x > minmax.max_x){
            visible = false;
            return;
        }

        minmax.min_y = std::max(0, screenY_centre-(int)sizePixels);
        minmax.max_y = std::min((WINDOWBUFFER.h - 1), screenY_centre + (int)sizePixels);
        if (minmax.min_y > minmax.max_y){
            visible = false;
            return;
        }
        
        
        visible = true;
        
    }
    
    void render(){
        auto drawFn = (a==1 ? &WindowBuffer::batchDrawAtPos : &WindowBuffer::batchDrawAtPos_transparent);
        
        (WINDOWBUFFER.*drawFn)(
            screenX_centre,
            screenY_centre,
            z_depth,
            r,
            g,
            b,
            a,
            sizePixels,
            sizePixels,
            minmax
            
        );
            
        /*
        for (int px = 0; px < sizePixels; px++) {
            for (int py = 0; py < sizePixels; py++) {
                WINDOWBUFFER.drawAtSafe(
                    screenX - half + px,
                    screenY - half + py,
                    1/cam.z,
                    (int)r,
                    (int)g,
                    (int)b 
                );
            }
        }
        */
    }
    
    void quick_render(){
        
        auto drawFn = (a==1 ? &WindowBuffer::quickDraw : &WindowBuffer::quickDraw_transparent);
        (WINDOWBUFFER.*drawFn)(
            screenX_centre,
            screenY_centre,
            z_depth,
            r,
            g,
            b,
            a,
            sizePixels,
            sizePixels,
            minmax
        );
    }
};
std::vector<Point3D> points;


struct LinePixels{
    std::vector<int> xs;
    std::vector<int> ys;
    std::vector<double> zs;
    std::vector<uint32_t> colours;
};
struct Line3D{
    Point3D point1;
    Point3D point2;
    
    Point3D clipped_point1;
    Point3D clipped_point2;
    
    int width = 1;
    
    LinePixels pixel_locations; //x,y,z
    int line_length;
    bool l_to_r;
    bool visible;
    bool in_bounds;
    int skip_size;
    
        
    void merge(LinePixels lp){
        pixel_locations.xs.insert(pixel_locations.xs.end(), lp.xs.begin(), lp.xs.end());
        pixel_locations.ys.insert(pixel_locations.ys.end(), lp.ys.begin(), lp.ys.end());
        pixel_locations.zs.insert(pixel_locations.zs.end(), lp.zs.begin(), lp.zs.end());
        pixel_locations.colours.insert(pixel_locations.colours.end(), lp.colours.begin(), lp.colours.end());
    }
    
    inline bool clipPlane (const double &p, const double &q, double &t0, double &t1){
        if (p == 0.0)
        {
            if (q < 0.0)
                return false; // parallel and outside
            return true;
        }

        double r = q / p;

        if (p < 0.0)
        {
            if (r > t1) return false;
            if (r > t0) t0 = r;
        }
        else
        {
            if (r < t0) return false;
            if (r < t1) t1 = r;
        }

        return true;
    }
    
    bool clipLineToFrustum(
        Vec3& A,
        Vec3& B,
        double nearPlane,
        double& t0,
        double& t1)
    {
        t0 = 0.0;
        t1 = 1.0;

        Vec3 d {
            B.x - A.x,
            B.y - A.y,
            B.z - A.z
        };

        // Near plane: z >= nearPlane  →  nearPlane - z <= 0
        double f = CAMERA3D.f;
        double azf = A.z/f;
        double dzf = d.z/f;
        if (!clipPlane(-d.z, A.z - nearPlane, t0,t1))
            return false;

        // Left: x >= -z  →  x + z >= 0
        if (!clipPlane(-(d.x + dzf), A.x + azf, t0,t1)){
            return false;}

        // Right: x <= z  →  x - z <= 0
        if (!clipPlane(d.x - dzf, azf - A.x, t0,t1)){
            return false;}

        // Bottom: y >= -z  →  y + z >= 0
        if (!clipPlane(-(d.y + dzf), A.y + azf, t0,t1)){
            return false;}

        // Top: y <= z  →  y - z <= 0
        if (!clipPlane(d.y - dzf, azf - A.y, t0,t1)){
            return false;}

        if (t0 > t1)
            return false;

        A = lerp_vec(A, B, t0);
        B = lerp_vec(A, B, t1);

        return true;
    }
    
    inline void projectToScreen(
        Vec3& p,
        int& screenX,
        int& screenY,
        double f,
        double& depth)
    {
        double invZ = 1.0 / p.z;
        if (CAMERA3D.lens==1){
            p.x *= f * invZ;
            p.y *= f * invZ;
        }

        screenX = std::clamp((int)((p.x + 1.0) * half_W), 0, WIDTH-1);
        screenY = std::clamp((int)((p.y + 1.0) * half_H), 0, HEIGHT-1);

        depth = invZ;
    }
    
    void plotLineLow(int x0, int y0, int x1, int y1, LinePixels &pixel_locs){
        int dx = x1 - x0;
        int dy = y1 - y0;
        line_length = (std::max(dx, dy)/skip_size) + 1; //for depth and colour blends
        
        dx = x1 - x0;
        dy = y1 - y0;
        int yi = 1;
        if (dy < 0){
            yi = -1;
            dy = -dy;
        }
        int D = (2 * dy) - dx;
        
        int y = y0;
        int new_line_length = (std::max(dx, dy)/skip_size) + 1;
        pixel_locs.xs.reserve(new_line_length);
        pixel_locs.ys.reserve(new_line_length);
        
        int ifcase = (2 * (dy - dx));
        int elsecase = 2*dy;
        
        for (int x = x0; x <= x1; x +=skip_size) {
            pixel_locs.xs.push_back(x);
            pixel_locs.ys.push_back(y);
            
            for (int s = 0; s < skip_size; s++) {
                if (D > 0) {
                    y += yi;
                    D += ifcase;
                } else {
                    D += elsecase;
                }
            }
        }
        
    }
    void plotLineHigh(int x0, int y0, int x1, int y1, LinePixels &pixel_locs){
        int dx = x1 - x0;
        int dy = y1 - y0;
        line_length = (std::max(dx, dy)/skip_size) + 1;
        
        dx = x1 - x0;
        dy = y1 - y0;
        int xi = 1;
        if (dx < 0){
            xi = -1;
            dx = -dx;
        }
        int D = (2 * dx) - dy;
        int x = x0;
        int new_line_length = (std::max(dx, dy)/skip_size) + 1;
        pixel_locs.xs.reserve(new_line_length);
        pixel_locs.ys.reserve(new_line_length);

        int ifcase = (2 * (dx - dy));
        int elsecase = 2*dx;
        
        for (int y = y0;y<=y1;y+=skip_size){
            pixel_locs.xs.emplace_back(x);
            pixel_locs.ys.emplace_back(y);
            
            for (int s = 0; s < skip_size; s++) {
                if (D > 0){
                    x = x + xi;
                    D = D + ifcase;
                }else{
                    D = D + elsecase;
                }
            }
        }
    }

    LinePixels bres(double x0, double y0, double x1, double y1){
        LinePixels pixel_locs;
        int x0i = (int)x0;
        int y0i = (int)y0;
        int x1i = (int)x1;
        int y1i = (int)y1;
        
        
        if (abs(y1i - y0i) < abs(x1i - x0i)){
            if (x0i > x1i){
                plotLineLow(x1i, y1i, x0i, y0i, pixel_locs);
                //std::cout<<"A  ";
                l_to_r = 0;
            }else{
                plotLineLow(x0i, y0i, x1i, y1i, pixel_locs);
                //std::cout<<"B  ";
                l_to_r = 1;
            }
        }else{
            if (y0i > y1i){
                plotLineHigh(x1i, y1i, x0i, y0i, pixel_locs);
                //std::cout<<"C  ";
                l_to_r = 0;
            }else{
                plotLineHigh(x0i, y0i, x1i, y1i, pixel_locs);
                //std::cout<<"D  ";
                l_to_r = 1;
            }
        }
        return pixel_locs;
    }
    
    void rasterizeLine(int x0, int y0, int x1, int y1)
    {
        pixel_locations = bres(x0,y0,x1,y1);
        //int val;
        //std::cin>>val;
    }
    void depth_colour_raster(double z0, double z1) {
        
        int pixel_count = pixel_locations.xs.size();
        if (pixel_count < 1) return;
        
        pixel_locations.zs.resize(pixel_count);
        pixel_locations.colours.resize(pixel_count);
        
        int start = l_to_r ? 0 : pixel_count - 1;
        int end = l_to_r ? pixel_count : -1;
        int step = l_to_r ? 1 : -1;
        
        double z_start = z0;
        double r = clipped_point1.r;
        double g = clipped_point1.g;
        double b = clipped_point1.b;

        double z_inc = (z1 - z0)/line_length;
        double r_inc = (clipped_point2.r - clipped_point1.r) / double(line_length);
        double g_inc = (clipped_point2.g - clipped_point1.g) / double(line_length);
        double b_inc = (clipped_point2.b - clipped_point1.b) / double(line_length);
        
        for (int i = start; i != end; i += step) {
            pixel_locations.zs[i] = z_start;

            uint32_t packed =
                (uint32_t(b)) |
                (uint32_t(g) << 8) |
                (uint32_t(r) << 16);

            pixel_locations.colours[i] = packed;

            z_start += z_inc;
            r += r_inc;
            g += g_inc;
            b += b_inc;
        }
    }
    
    
    void load_render()
    {        
        Vec3 A = worldToCameraMatrix(
            { point1.x, point1.y, point1.z },
            CAMERA3D.position,
            CAMERA3D.viewRot
        );

        Vec3 B = worldToCameraMatrix(
            { point2.x, point2.y, point2.z },
            CAMERA3D.position,
            CAMERA3D.viewRot
        );       
        

        double t0, t1;
        pixel_locations.xs.clear();
        pixel_locations.ys.clear();
        pixel_locations.zs.clear();
        pixel_locations.colours.clear();

        if (!clipLineToFrustum(A, B, CAMERA3D.nearPlane, t0, t1))
        {
            visible = false;
            return;
        }

        visible = true;

        int x0, y0, x1, y1;
        double z0, z1;
        
        projectToScreen(A, x0, y0, CAMERA3D.f, z0);
        projectToScreen(B, x1, y1, CAMERA3D.f, z1);
        
        //clipped_point1 = point1;
        //clipped_point2 = point2;

        clipped_point1.screenX_centre = x0;
        clipped_point1.screenY_centre = y0;
        clipped_point2.screenX_centre = x1;
        clipped_point2.screenY_centre = y1;
        
        int point_distance = (std::max(abs(x1-x0),abs(y1-y0))+1);
        int skip_mult = std::max(0,std::min(5,std::max(WIDTH,HEIGHT)/(point_distance*20)-2));
        
        skip_size = int((std::max(1,(int)(std::min(A.z,B.z))/3))+skip_mult); //further away = less line, smaller line = less line
        
        in_bounds = false;
        if ((x0>=0 && x0<WIDTH && y0>=0 && y0<HEIGHT) && (x1>=0 && x1<WIDTH && y1>=0 && y1<HEIGHT)){
            in_bounds = true;
        }

        clipped_point1.z_depth = z0;
        clipped_point2.z_depth = z1;

        // Correct color interpolation after clipping
        int tr =  (point2.r - point1.r);
        int tg =  (point2.g - point1.g);
        int tb =  (point2.b - point1.b);
        clipped_point1.r = point1.r + tr * t0;
        clipped_point1.g = point1.g + tg * t0;
        clipped_point1.b = point1.b + tb * t0;

        clipped_point2.r = point1.r + tr * t1;
        clipped_point2.g = point1.g + tg * t1;
        clipped_point2.b = point1.b + tb * t1;

        rasterizeLine(x0, y0, x1, y1);
        
        depth_colour_raster(z0, z1);
    }
    
    
    void render(){
        if (!in_bounds){
        WINDOWBUFFER.drawLineAtSafe(
            pixel_locations.xs,
            pixel_locations.ys,
            pixel_locations.zs,
            pixel_locations.colours
        );
        }
        //std::cout<<pixel_locations.xs.size()<<" ";
        WINDOWBUFFER.drawLineQuick(
            pixel_locations.xs,
            pixel_locations.ys,
            pixel_locations.zs,
            pixel_locations.colours
        );
        //std::cout<<"r ";
    }
    
    
};
std::vector<Line3D> lines;









struct rastered_Tri{
    
    double dm1;
    double dm2;
    double dm3;
    int starting_y;
    int starting_x;
    int intermediate_y;
    int intermediate_x;
    int ending_y;
    int ending_x;
    bool cross;
    
    Vec3 point_A;
    Vec3 point_B;
    Vec3 point_C;
    uint32_t col_A;
    uint32_t col_B;
    uint32_t col_C;
    double transparencyA;
    double transparencyB;
    double transparencyC;
    UV2 uv_A;
    UV2 uv_B;
    UV2 uv_C;
};

struct BandRasterWork {
    int triangle_id;
    int raster_record_index = -1;
};

struct RasterRec {
    double dm1;
    double dm2;
    double dm3;
    int starting_y;
    int starting_x;
    int intermediate_y;
    int intermediate_x;
    int ending_y;
    int ending_x;
    bool cross;
    Vec3 point_A;
    Vec3 point_B;
    Vec3 point_C;
    uint32_t col_A;
    uint32_t col_B;
    uint32_t col_C;
};

struct WorkerRasterBins {
    alignas(64) std::vector<BandRasterWork> bands[RASTER_BAND_COUNT];
    std::vector<RasterRec> records;
    uint64_t opaque_triangles = 0;
    uint64_t raster_subtriangles = 0;
};


struct Plane {
    double a, b, c, d;  // plane equation: ax + by + cz + d = 0

    double distance(const Vec3& p) const {
        return a*p.x + b*p.y + c*p.z + d;
    }

    bool inside(const Vec3& p) const {
        return distance(p) >= 0.0;
    }
};

struct ClipVertex {
    Vec3 pos;
    UV2 uv;
    int r;
    int g;
    int b;
    double a;
    
    uint32_t to_uint(){
        uint32_t out =
            (uint32_t(int(r)) << 16) |
            (uint32_t(int(g)) << 8)  |
            (uint32_t(int(b)));
        return out;
    }
};

// A triangle can gain at most one vertex for each clipping plane.  This
// renderer clips against the near plane plus the four side planes, so the
// clipped polygon has at most 3 + 5 = 8 vertices.  The fan triangulation below
// therefore needs at most 8 - 2 = 6 raster triangles.
constexpr int CLIP_PLANE_COUNT = 5;
constexpr int MAX_CLIPPED_POLYGON_VERTICES = 3 + CLIP_PLANE_COUNT;
constexpr int MAX_RASTERED_TRIANGLES = MAX_CLIPPED_POLYGON_VERTICES - 2;


struct Triangle3D{
    Point3D point1;
    Point3D point2;
    Point3D point3;
    
    Vec3 A;
    Vec3 B;
    Vec3 C;
    
    bool filled = true;
    
    double close_point;
    double far_point;
    int top_y;
    int bottom_y;
    
    uint32_t ID;
    Graphics::TextureId texture_id = Graphics::InvalidTexture;
    bool textured = false;
    Graphics::TextureAddressMode address_u = Graphics::TextureAddressMode::Clamp;
    Graphics::TextureAddressMode address_v = Graphics::TextureAddressMode::Clamp;
    
    bool visible;
    bool is_point_cluster;
    
    rastered_Tri rastered_tris[MAX_RASTERED_TRIANGLES];
    int rstr_count;
    uint64_t prepared_world_revision = UINT64_MAX;
    uint64_t prepared_camera_revision = UINT64_MAX;
    
    int clust_dist = 2;
    
    bool get_transparency(){
        return (point1.a==1 && point2.a==1 && point3.a==1);
    }
    
    void rasterizeTriangle(Vec3& point_A, Vec3& point_B, Vec3& point_C,
        double &dm1, double &dm2, double &dm3, 
        int &starting_y, int &starting_x, 
        int &intermediate_y, int &intermediate_x,
        int &ending_y, int &ending_x,
        bool &cross){
        
        starting_y = point_A.y;
        starting_x = point_A.x;
        
        intermediate_y = point_B.y;
        intermediate_x = point_B.x;
        
        ending_y = point_C.y;
        ending_x = point_C.x;

        if (intermediate_y < starting_y){
            std::swap(starting_y, intermediate_y);
            std::swap(starting_x, intermediate_x);
        }
        if (ending_y < starting_y){
            std::swap(starting_y, ending_y);
            std::swap(starting_x, ending_x);
        }
        if (ending_y < intermediate_y){
            std::swap(intermediate_y, ending_y);
            std::swap(intermediate_x, ending_x);
        }
        
        //branchless
        dm1 = (1-(ending_y == starting_y)) * ((double)(ending_x-starting_x)/(double)(ending_y-starting_y));
        dm2 = (1-(intermediate_y == starting_y)) * ((double)(intermediate_x-starting_x)/(double)(intermediate_y-starting_y));
        dm3 = (1-(ending_y == intermediate_y)) * ((double)(ending_x-intermediate_x)/(double)(ending_y-intermediate_y));
        
        int cross_check = (ending_x-starting_x)*(intermediate_y-starting_y)-(ending_y-starting_y)*(intermediate_x-starting_x);
        cross = (cross_check>0);
        
    }
    
    
    Vec3 projectToScreen(
        Vec3 p,
        double f)
    {
        double invZ = 1.0 / p.z;
        if (CAMERA3D.lens==1){
            p.x *= f * invZ;
            p.y *= f * invZ;
        }

        p.x = (int)((p.x + 1.0) * half_W);
        p.y = (int)((p.y + 1.0) * half_H);

        p.z = invZ;
        
        return p;
    }
    
    ClipVertex intersectPlane(
        const Plane& plane,
        const ClipVertex& P,
        const ClipVertex& Q)
    {
        double dP = plane.distance(P.pos);
        double dQ = plane.distance(Q.pos);
        double t = dP / (dP - dQ);

        ClipVertex out;
        out.pos.x = P.pos.x + t * (Q.pos.x - P.pos.x);
        out.pos.y = P.pos.y + t * (Q.pos.y - P.pos.y);
        out.pos.z = P.pos.z + t * (Q.pos.z - P.pos.z);
        out.uv.u = P.uv.u + t * (Q.uv.u - P.uv.u);
        out.uv.v = P.uv.v + t * (Q.uv.v - P.uv.v);

        out.r = P.r + t * (Q.r - P.r);
        out.g = P.g + t * (Q.g - P.g);
        out.b = P.b + t * (Q.b - P.b);
        out.a = P.a + t * (Q.a - P.a);

        return out;
    }
    
    void clipPolygonAgainstPlane(std::vector<ClipVertex>& input,const Plane& plane, std::vector<ClipVertex>& output){
        output.clear();

        if (input.empty()){
            return;
        }
        
        bool currIn = plane.inside(input[0].pos);
        bool nextIn;
        const size_t n = input.size();
        for (size_t i = 0; i < n; ++i) {

            const ClipVertex& curr = input[i];
            const ClipVertex& next = input[(i + 1 == n) ? 0 : i + 1];
            
            nextIn = plane.inside(next.pos);
            if (currIn != nextIn){
                output.emplace_back(intersectPlane(plane, curr, next));
            }
            if (nextIn){
                output.emplace_back(next);
            }
            
            currIn = nextIn;
        }

        std::swap(input,output);
    }
    
    
    void load_render(){
        A = worldToCameraMatrix(
            { point1.x, point1.y, point1.z },
            CAMERA3D.position,
            CAMERA3D.viewRot
        );

        B = worldToCameraMatrix(
            { point2.x, point2.y, point2.z },
            CAMERA3D.position,
            CAMERA3D.viewRot
        );
        
        C = worldToCameraMatrix(
            { point3.x, point3.y, point3.z },
            CAMERA3D.position,
            CAMERA3D.viewRot
        );
        
        if (get_transparency()){
            Vec3 e1 = B - A;
            Vec3 e2 = C - A;

            Vec3 normal = cross(e1, e2);
            
            double facing = dot(normal, A); //backface culling if not transparent

            if (facing > 0.0) {
                visible = false;
                return;
            }
        }
        
        is_point_cluster = false;
        rstr_count = 0;
        
        close_point = std::max({A.z,B.z,C.z});
        far_point = std::min({A.z,B.z,C.z});

        // Do not project vertices before clipping. A vertex behind the near
        // plane can produce an enormous/invalid screen coordinate, and those
        // values are not valid raster bounds for the clipped polygon.
        auto insideFrustum = [&](const Vec3& p) {
            if (!(p.z > CAMERA3D.nearPlane)) {
                return false;
            }
            const double ndc_x = CAMERA3D.lens == 1
                ? p.x * CAMERA3D.f / p.z : p.x;
            const double ndc_y = CAMERA3D.lens == 1
                ? p.y * CAMERA3D.f / p.z : p.y;
            return ndc_x >= -1.0 && ndc_x <= 1.0 &&
                   ndc_y >= -1.0 && ndc_y <= 1.0;
        };

        const bool allInside = insideFrustum(A) && insideFrustum(B) &&
                               insideFrustum(C);

        std::vector<ClipVertex> poly;
        poly.reserve(15);
        poly.emplace_back(ClipVertex{A,{point1.u, point1.v},point1.r, point1.g, point1.b, point1.a});
        poly.emplace_back(ClipVertex{B,{point2.u, point2.v},point2.r, point2.g, point2.b, point2.a});
        poly.emplace_back(ClipVertex{C,{point3.u, point3.v},point3.r, point3.g, point3.b, point3.a});
        std::vector<ClipVertex> poly_swap;
        if (!allInside){
            
            poly_swap.reserve(15);//2**4-1
            
            Plane nearPlane  {0, 0, 1, -CAMERA3D.nearPlane};
            Plane leftPlane  {CAMERA3D.f, 0, 1, 0};
            Plane rightPlane {-CAMERA3D.f, 0, 1, 0};
            Plane topPlane   {0,-CAMERA3D.f, 1, 0};
            Plane bottomPlane{0, CAMERA3D.f, 1, 0};
            
            clipPolygonAgainstPlane(poly, nearPlane, poly_swap);
            clipPolygonAgainstPlane(poly, leftPlane, poly_swap);
            clipPolygonAgainstPlane(poly, rightPlane, poly_swap);
            clipPolygonAgainstPlane(poly, topPlane, poly_swap);
            clipPolygonAgainstPlane(poly, bottomPlane, poly_swap);
            
            if (poly.size() < 3){
                visible = false;
                return;
            }
        }

        
        visible = true;
        
        for (ClipVertex& v : poly){
            v.pos = projectToScreen(v.pos, CAMERA3D.f);
        }

        // These bounds must describe the clipped/projected polygon, not the
        // original triangle. The original vertices may be behind the camera,
        // so their projected bounds can omit the actual visible polygon from
        // the raster bands entirely.
        double min_screen_y = HEIGHT;
        double max_screen_y = 0.0;
        double min_screen_x = WIDTH;
        double max_screen_x = 0.0;
        for (const ClipVertex& v : poly) {
            min_screen_x = std::min(min_screen_x, v.pos.x);
            max_screen_x = std::max(max_screen_x, v.pos.x);
            min_screen_y = std::min(min_screen_y, v.pos.y);
            max_screen_y = std::max(max_screen_y, v.pos.y);
        }
        top_y = static_cast<int>(std::floor(min_screen_y));
        bottom_y = static_cast<int>(std::ceil(max_screen_y));

        // Perform the point-cluster test after clipping as well. Testing the
        // pre-clipped projection can mistake a near-plane triangle for a tiny
        // triangle because one or more projected coordinates are invalid.
        if (max_screen_x - min_screen_x < clust_dist &&
            max_screen_y - min_screen_y < clust_dist) {
            is_point_cluster = true;
            visible = true;
            return;
        }
        
        rastered_Tri tri_poly;
        double dm1 = 0;
        double dm2 = 0;
        double dm3 = 0; 
        int starting_y = 0;
        int starting_x = 0; 
        int intermediate_y = 0;
        int intermediate_x = 0;
        int ending_y = 0;
        int ending_x = 0;
        bool cross = false;
        
        std::vector<int> xs1;
        std::vector<int> xs2;
        std::vector<int> ys;
        
        for (int i = 1; i < int(poly.size()) - 1; ++i) {
            // Sort complete vertices together. rasterizeTriangle's old
            // position-only swaps could detach UVs from their attributes and
            // also mutate the shared fan vertex for later clipped triangles.
            ClipVertex raster_v0 = poly[0];
            ClipVertex raster_v1 = poly[i];
            ClipVertex raster_v2 = poly[i + 1];
            if (raster_v1.pos.y < raster_v0.pos.y) {
                std::swap(raster_v0, raster_v1);
            }
            if (raster_v2.pos.y < raster_v0.pos.y) {
                std::swap(raster_v0, raster_v2);
            }
            if (raster_v2.pos.y < raster_v1.pos.y) {
                std::swap(raster_v1, raster_v2);
            }

            rasterizeTriangle(raster_v0.pos, raster_v1.pos, raster_v2.pos,
                dm1, dm2, dm3, 
                starting_y, starting_x, 
                intermediate_y, intermediate_x,
                ending_y, ending_x,
                cross);
            
            tri_poly.dm1=dm1;
            tri_poly.dm2=dm2;
            tri_poly.dm3=dm3;
            tri_poly.starting_y=starting_y;
            tri_poly.starting_x=starting_x;
            tri_poly.intermediate_y=intermediate_y;
            tri_poly.intermediate_x=intermediate_x;
            tri_poly.ending_y=ending_y;
            tri_poly.ending_x=ending_x;
            tri_poly.cross=cross;
            
            tri_poly.point_A = raster_v0.pos;
            tri_poly.col_A = raster_v0.to_uint();
            tri_poly.transparencyA = raster_v0.a;
            
            tri_poly.point_B = raster_v1.pos;
            tri_poly.col_B = raster_v1.to_uint();
            tri_poly.transparencyB = raster_v1.a;
            
            tri_poly.point_C = raster_v2.pos;
            tri_poly.col_C = raster_v2.to_uint();
            tri_poly.transparencyC = raster_v2.a;
            tri_poly.uv_A = raster_v0.uv;
            tri_poly.uv_B = raster_v1.uv;
            tri_poly.uv_C = raster_v2.uv;
            // The capacity follows directly from the maximum clipped polygon
            // size above. Keep this guard here so a future clipping-plane
            // change cannot silently corrupt Triangle3D state.
            if (rstr_count >= MAX_RASTERED_TRIANGLES) {
                visible = false;
                rstr_count = 0;
                return;
            }
            rastered_tris[rstr_count] = tri_poly;
            rstr_count++;
        }
        
        poly.clear();
        poly_swap.clear();
        //*/visible = false;
    }
    
    void render(int row_lo = INT_MIN, int row_hi = INT_MAX){
        
        auto drawFn = filled
            ? ( get_transparency() ? &WindowBuffer::drawTriangle : &WindowBuffer::drawTriangle_transparent)
            : &WindowBuffer::drawTriangle_unfilled;

        for (int tri_p_count = 0; tri_p_count < rstr_count; ++tri_p_count) {
            rastered_Tri& tri_poly = rastered_tris[tri_p_count];

            // get_transparency() is legacy-named and returns true for opaque
            // triangles (all vertex alpha values are 1).
            if (textured && !get_transparency()) {
                (WINDOWBUFFER.*drawFn)(
                    tri_poly.dm1,
                    tri_poly.dm2,
                    tri_poly.dm3,
                    tri_poly.starting_y,
                    tri_poly.starting_x,
                    tri_poly.intermediate_y,
                    tri_poly.intermediate_x,
                    tri_poly.ending_y,
                    tri_poly.ending_x,
                    tri_poly.cross,
                    row_lo, row_hi,
                    tri_poly.point_A, tri_poly.col_A, tri_poly.transparencyA,
                    tri_poly.point_B, tri_poly.col_B, tri_poly.transparencyB,
                    tri_poly.point_C, tri_poly.col_C, tri_poly.transparencyC
                );
                continue;
            }

            if (textured) {
                WINDOWBUFFER.drawTriangle_textured(
                    tri_poly.dm1,
                    tri_poly.dm2,
                    tri_poly.dm3,
                    tri_poly.starting_y,
                    tri_poly.starting_x,
                    tri_poly.intermediate_y,
                    tri_poly.intermediate_x,
                    tri_poly.ending_y,
                    tri_poly.ending_x,
                    tri_poly.cross,
                    row_lo, row_hi,
                    tri_poly.point_A, tri_poly.uv_A,
                    tri_poly.point_B, tri_poly.uv_B,
                    tri_poly.point_C, tri_poly.uv_C,
                    texture_id,
                    address_u,
                    address_v
                );
                continue;
            }

            (WINDOWBUFFER.*drawFn)(
                tri_poly.dm1,
                tri_poly.dm2,
                tri_poly.dm3,
                tri_poly.starting_y,
                tri_poly.starting_x,
                tri_poly.intermediate_y,
                tri_poly.intermediate_x,
                tri_poly.ending_y,
                tri_poly.ending_x,
                tri_poly.cross,
                row_lo, row_hi,
                tri_poly.point_A, tri_poly.col_A, tri_poly.transparencyA,
                tri_poly.point_B, tri_poly.col_B, tri_poly.transparencyB,
                tri_poly.point_C, tri_poly.col_C, tri_poly.transparencyC
            );
        }
        
        //int pause;std::cin>>pause;
        
    }

};
std::vector<Triangle3D> triangles;







std::vector<Triangle3D> slicing(std::vector<Triangle3D>& arr, int X, int Y){
    auto start = arr.begin() + X;
    auto end = arr.begin() + Y + 1;
    std::vector<Triangle3D> result(Y - X + 1);
    copy(start, end, result.begin());
    return result;
}

void replace_slice(std::vector<Triangle3D>& original,const std::vector<Triangle3D>& subset,int X) {
    std::copy(subset.begin(), subset.end(), original.begin() + X);
}
struct Mesh3D{
    uint64_t mesh_ID;
    std::string mesh_class;

    int start_index;
    int end_index;

    Vec3 centre_position;
    double scale;
    double furthest_point_radius;
    Quaternion orientation = Quaternion::identity();
    std::tuple<int,int,int,double> average_col;
    
    double world_radius;
    double screen_radius;
    
    int clust_dist = 2;
    bool use_point_cluster = false;
    uint64_t world_revision = 0;
    
    //canonical radius of the 1 x 1 cube is 0.0707107
    
    Vec3 projectToScreen(Vec3 p,double f){
        double invZ = 1.0 / p.z;
        if (CAMERA3D.lens==1){
            p.x *= f * invZ;
            p.y *= f * invZ;
        }

        p.x = (int)((p.x + 1.0) * half_W);
        p.y = (int)((p.y + 1.0) * half_H);

        p.z = invZ;
        
        return p;
    }
    
    double find_mesh_screen_radius()
    {
        Vec3 camCenter = worldToCameraMatrix(
            centre_position,
            CAMERA3D.position,
            CAMERA3D.viewRot
        );
        
        world_radius = furthest_point_radius * scale;
        if (camCenter.z <= CAMERA3D.nearPlane){
            
            if (camCenter.z+world_radius <= CAMERA3D.nearPlane){
                return 0.0;
            }
            
            return clust_dist+1;
        }
        
        screen_radius = CAMERA3D.f * half_W / camCenter.z;

        return world_radius * screen_radius;
    }
    
    
    bool is_mesh_radius_visible(){
        use_point_cluster = false;
        Vec3 camCenter = worldToCameraMatrix(
            centre_position,
            CAMERA3D.position,
            CAMERA3D.viewRot
        );

        world_radius = furthest_point_radius * scale;
        if (camCenter.z + world_radius <= CAMERA3D.nearPlane) {
            // The caller turns rejected meshes into point clusters.  A mesh
            // fully behind the near plane must therefore have a zero-sized
            // cluster rather than an uninitialized screen radius.
            screen_radius = 0.0;
            return false;
        }

        double projected_depth = std::max(camCenter.z, CAMERA3D.nearPlane);
        screen_radius = CAMERA3D.f * half_W / projected_depth;
        double projected_radius = world_radius * screen_radius;

        // Small meshes become point clusters instead of entering triangle work.
        if (camCenter.z > CAMERA3D.nearPlane && projected_radius <= clust_dist) {
            use_point_cluster = true;
            return false;
        }

        // Reject bounding spheres completely outside the screen frustum.
        double screen_x = (camCenter.x * CAMERA3D.f / projected_depth + 1.0) * half_W;
        double screen_y = (camCenter.y * CAMERA3D.f / projected_depth + 1.0) * half_H;
        if (screen_x + projected_radius < 0 || screen_x - projected_radius >= WIDTH ||
            screen_y + projected_radius < 0 || screen_y - projected_radius >= HEIGHT) {
            return false;
        }

        return true;
    };
    
    void scale_mesh(double scale_percent){
        std::vector<Triangle3D> triangle_subset = slicing(triangles, start_index, end_index);
        
        scale = scale*scale_percent;
        
        for (Triangle3D& tri : triangle_subset){
            tri.point1.x = centre_position.x + scale_percent * (tri.point1.x - centre_position.x);
            tri.point2.x = centre_position.x + scale_percent * (tri.point2.x - centre_position.x);
            tri.point3.x = centre_position.x + scale_percent * (tri.point3.x - centre_position.x);
            
            tri.point1.y = centre_position.y + scale_percent * (tri.point1.y - centre_position.y);
            tri.point2.y = centre_position.y + scale_percent * (tri.point2.y - centre_position.y);
            tri.point3.y = centre_position.y + scale_percent * (tri.point3.y - centre_position.y);
            
            tri.point1.z = centre_position.z + scale_percent * (tri.point1.z - centre_position.z);
            tri.point2.z = centre_position.z + scale_percent * (tri.point2.z - centre_position.z);
            tri.point3.z = centre_position.z + scale_percent * (tri.point3.z - centre_position.z);
            
        }
        replace_slice(triangles, triangle_subset, start_index);
    };
    
    void set_scale(double other_scale){
        scale_mesh( other_scale/scale );
        scale = other_scale;
    };
    
    void set_scale_with_offset(double other_scale, double offset){
        scale_mesh( (other_scale+offset)/scale );
        scale = (other_scale+offset);
    };
    
    void copy_scale_from(const Mesh3D& other){
        set_scale(other.scale);
    };
    
    void copy_scale_with_offset_from(const Mesh3D& other, double offset){
        set_scale_with_offset(other.scale,offset);
    };

    void rotate_mesh(int direction, double angle) {
        std::vector<Triangle3D> triangle_subset = slicing(triangles, start_index, end_index);

        Vec3 worldAxis;

        if (direction == 0){
            worldAxis = {1,0,0};
        }else if (direction == 1){
            worldAxis = {-1,0,0};
        }else if (direction == 2){
            worldAxis = {0,1,0};
        }else if (direction == 3){
            worldAxis = {0,-1,0};
        }else if (direction == 4){
            worldAxis = {0,0,1};
        }else if (direction == 5){
            worldAxis = {0,0,-1};
        }else return;

        Quaternion q = fromAxisAngle(worldAxis, angle);

        // world space rotation
        orientation = (q * orientation).normalized();

        for (Triangle3D& tri : triangle_subset) {
            Vec3 p1 {
                tri.point1.x - centre_position.x,
                tri.point1.y - centre_position.y,
                tri.point1.z - centre_position.z
            };

            Vec3 p2 {
                tri.point2.x - centre_position.x,
                tri.point2.y - centre_position.y,
                tri.point2.z - centre_position.z
            };

            Vec3 p3 {
                tri.point3.x - centre_position.x,
                tri.point3.y - centre_position.y,
                tri.point3.z - centre_position.z
            };

            p1 = rotateVec(q, p1);
            p2 = rotateVec(q, p2);
            p3 = rotateVec(q, p3);

            tri.point1.x = p1.x + centre_position.x;
            tri.point1.y = p1.y + centre_position.y;
            tri.point1.z = p1.z + centre_position.z;

            tri.point2.x = p2.x + centre_position.x;
            tri.point2.y = p2.y + centre_position.y;
            tri.point2.z = p2.z + centre_position.z;

            tri.point3.x = p3.x + centre_position.x;
            tri.point3.y = p3.y + centre_position.y;
            tri.point3.z = p3.z + centre_position.z;
        }

        replace_slice(triangles, triangle_subset, start_index);
    }

    void set_orientation(const Quaternion& target) {
        std::vector<Triangle3D> triangle_subset = slicing(triangles, start_index, end_index);

        Quaternion delta = (target * inverse(orientation)).normalized();

        for (Triangle3D& tri : triangle_subset) {
            Vec3 p1 {
                tri.point1.x - centre_position.x,
                tri.point1.y - centre_position.y,
                tri.point1.z - centre_position.z
            };

            Vec3 p2 {
                tri.point2.x - centre_position.x,
                tri.point2.y - centre_position.y,
                tri.point2.z - centre_position.z
            };

            Vec3 p3 {
                tri.point3.x - centre_position.x,
                tri.point3.y - centre_position.y,
                tri.point3.z - centre_position.z
            };

            p1 = rotateVec(delta, p1);
            p2 = rotateVec(delta, p2);
            p3 = rotateVec(delta, p3);

            tri.point1.x = p1.x + centre_position.x;
            tri.point1.y = p1.y + centre_position.y;
            tri.point1.z = p1.z + centre_position.z;

            tri.point2.x = p2.x + centre_position.x;
            tri.point2.y = p2.y + centre_position.y;
            tri.point2.z = p2.z + centre_position.z;

            tri.point3.x = p3.x + centre_position.x;
            tri.point3.y = p3.y + centre_position.y;
            tri.point3.z = p3.z + centre_position.z;
        }

        replace_slice(triangles, triangle_subset, start_index);

        orientation = target;
    }

    void copy_rotation_from(const Mesh3D& other) {
        set_orientation(other.orientation);
    }
    
        
    void move_mesh(int direction, double speed){ //input, w/s/a/d/q/e  ->0 ... 5
        std::vector<Triangle3D> triangle_subset = slicing(triangles,start_index,end_index);
        
        double x_move_dist = 0;
        double y_move_dist = 0;
        double z_move_dist = 0;
        
        if (direction == 0){
            z_move_dist=z_move_dist+speed;
        }
        else if (direction == 1){
            z_move_dist=z_move_dist-speed;
        }
        else if (direction == 2){
            x_move_dist=x_move_dist-speed;
        }
        else if (direction == 3){
            x_move_dist=x_move_dist+speed;
        }
        else if (direction == 4){
            y_move_dist=y_move_dist+speed;
        }
        else if (direction == 5){
            y_move_dist=y_move_dist-speed;
        }
        
        centre_position.x = centre_position.x+x_move_dist;
        centre_position.y = centre_position.y+y_move_dist;
        centre_position.z = centre_position.z+z_move_dist;
        
        for (Triangle3D& tri : triangle_subset){
            if (x_move_dist!=0){
                tri.point1.x=tri.point1.x+x_move_dist;
                tri.point2.x=tri.point2.x+x_move_dist;
                tri.point3.x=tri.point3.x+x_move_dist;
            }
            if (y_move_dist!=0){
                tri.point1.y=tri.point1.y+y_move_dist;
                tri.point2.y=tri.point2.y+y_move_dist;
                tri.point3.y=tri.point3.y+y_move_dist;
            }
            if (z_move_dist!=0){
                tri.point1.z=tri.point1.z+z_move_dist;
                tri.point2.z=tri.point2.z+z_move_dist;
                tri.point3.z=tri.point3.z+z_move_dist;
            }
            
        }
        replace_slice(triangles, triangle_subset, start_index);
    }
    
    void set_position(Vec3 new_position){
        std::vector<Triangle3D> triangle_subset = slicing(triangles,start_index,end_index);
        double new_x, new_y, new_z;
        new_x = new_position.x;
        new_y = new_position.y;
        new_z = new_position.z;
        
        double x_offset = new_x - centre_position.x;
        double y_offset = new_y - centre_position.y;
        double z_offset = new_z - centre_position.z;
        
        
        for (Triangle3D& tri : triangle_subset){
            tri.point1.x=tri.point1.x + x_offset;
            tri.point1.y=tri.point1.y + y_offset;
            tri.point1.z=tri.point1.z + z_offset;
            tri.point2.x=tri.point2.x + x_offset;
            tri.point2.y=tri.point2.y + y_offset;
            tri.point2.z=tri.point2.z + z_offset;
            tri.point3.x=tri.point3.x + x_offset;
            tri.point3.y=tri.point3.y + y_offset;
            tri.point3.z=tri.point3.z + z_offset;
        }
        
        centre_position.x = new_x;
        centre_position.y = new_y;
        centre_position.z = new_z;
        replace_slice(triangles, triangle_subset, start_index);
        
    }
    
    void copy_position_from(const Mesh3D& other){
        set_position(other.centre_position);
    }
    
    
    
    void colour_set(int r, int g, int b, double a){
        std::vector<Triangle3D> triangle_subset = slicing(triangles,start_index,end_index);
        for (Triangle3D& tri : triangle_subset){
            if (a>=0){
                tri.point1.a=a;
                tri.point2.a=a;
                tri.point3.a=a;
            }
            if (r>=0){
                tri.point1.r=r;
                tri.point2.r=r;
                tri.point3.r=r;
            }
            if (g>=0){
                tri.point1.g=g;
                tri.point2.g=g;
                tri.point3.g=g;
            }
            if (b>=0){
                tri.point1.b=b;
                tri.point2.b=b;
                tri.point3.b=b;
            }
        }
        replace_slice(triangles, triangle_subset, start_index);
        
    }
};
std::vector<Mesh3D> meshes;
uint64_t mesh_scene_generation = 0;
std::vector<int> mesh_scene_dirty_ids;

Triangle3D create_basic_tri(
    std::tuple<double, double, double> p1_pos,
    std::tuple<double, double, double> p2_pos,
    std::tuple<double, double, double> p3_pos,
    std::tuple<int, int, int, double> col);


void print_meshes(){
    for(Mesh3D mesh : meshes){
        std::cout<<mesh.mesh_ID<<" "<<mesh.mesh_class<<", ";
    };
    std::cout<<"\n";
};

uint64_t create_mesh(std::string mesh_class, int tri_count){
    Mesh3D new_mesh;
    new_mesh.mesh_ID = meshes.size();
    new_mesh.mesh_class = mesh_class;
    int end_index = triangles.size()-1;
    int start_index = end_index - tri_count+1;
    new_mesh.start_index = start_index;
    new_mesh.end_index = end_index;
    
    new_mesh.scale = 1;
    
    double centre_x = 0;
    double centre_y = 0;
    double centre_z = 0;
    int average_r = 0;
    int average_g = 0;
    int average_b = 0;
    double average_a = 1;
    std::vector<Triangle3D> triangle_subset = slicing(triangles,start_index,end_index);
    for (Triangle3D& tri : triangle_subset){
        centre_x = centre_x+tri.point1.x;
        centre_x = centre_x+tri.point2.x;
        centre_x = centre_x+tri.point3.x;
        
        centre_y = centre_y+tri.point1.y;
        centre_y = centre_y+tri.point2.y;
        centre_y = centre_y+tri.point3.y;
        
        centre_z = centre_z+tri.point1.z;
        centre_z = centre_z+tri.point2.z;
        centre_z = centre_z+tri.point3.z;
        
        average_r = average_r+tri.point1.r;
        average_r = average_r+tri.point2.r;
        average_r = average_r+tri.point3.r;
        
        average_g = average_g+tri.point1.g;
        average_g = average_g+tri.point2.g;
        average_g = average_g+tri.point3.g;
        
        average_b = average_b+tri.point1.b;
        average_b = average_b+tri.point2.b;
        average_b = average_b+tri.point3.b;
        
        average_a = average_a+tri.point1.a;
        average_a = average_a+tri.point2.a;
        average_a = average_a+tri.point3.a;
    };
    int vertex_count = tri_count*3;
    centre_x = centre_x/vertex_count;
    centre_y = centre_y/vertex_count;
    centre_z = centre_z/vertex_count;
    average_r = int(average_r/vertex_count);
    average_g = int(average_g/vertex_count);
    average_b = int(average_b/vertex_count);
    average_a = average_a/(vertex_count+1);
    
    //for textures we will replace the triangle points with just an average texture face colour for the tri (initialised avg for textures)
    
    new_mesh.average_col = std::tuple(average_r,average_g,average_b,average_a);
    
    Vec3 centre_position = {centre_x,centre_y,centre_z};
    double furthest_distance = 0;
    
    
    int tri_ID = 0;
    for (Triangle3D& tri : triangle_subset){
        Vec3 p1pos = {tri.point1.x,tri.point1.y,tri.point1.z};
        Vec3 p2pos = {tri.point2.x,tri.point2.y,tri.point2.z};
        Vec3 p3pos = {tri.point3.x,tri.point3.y,tri.point3.z};
        double d1 = Vec3distance_circle(centre_position,p1pos);
        if (d1>furthest_distance){
            furthest_distance=d1;
        }
        double d2 = Vec3distance_circle(centre_position,p2pos);
        if (d2>furthest_distance){
            furthest_distance=d2;
        }
        double d3 = Vec3distance_circle(centre_position,p3pos);
        if (d3>furthest_distance){
            furthest_distance=d3;
        }
        tri_ID++;
    }
    new_mesh.furthest_point_radius = furthest_distance;
    
    new_mesh.centre_position = centre_position;
    new_mesh.orientation = Quaternion::identity();
    
    meshes.push_back(new_mesh);
    
    return new_mesh.mesh_ID;
};




std::tuple<int,int,int,double> random_col(std::tuple<int,int,int,double> col){
    int r,g,b;
    double a;
    std::tie(r,g,b,a) = col;
    
    r=r-10+rand()%20;
    g=g-10+rand()%20;
    b=b-10+rand()%20;
    
    if (r<0){r=0;}
    if (r>255){r=255;}
    
    if (g<0){g=0;}
    if (g>255){g=255;}
    
    if (b<0){b=0;}
    if (b>255){b=255;}
    return std::tuple(r,g,b,a);
}

Triangle3D create_basic_tri(std::tuple<double,double,double> p1_pos, std::tuple<double,double,double> p2_pos, std::tuple<double,double,double> p3_pos, std::tuple<int,int,int,double> col){ //colour here is rgba
    
    
    Triangle3D new_triangle;
    
    int r,g,b;
    double a;
    std::tie(r,g,b,a) = col;
    
    double p1x,p1y,p1z;
    std::tie(p1x,p1y,p1z) = p1_pos;
    double p2x,p2y,p2z;
    std::tie(p2x,p2y,p2z) = p2_pos;
    double p3x,p3y,p3z;
    std::tie(p3x,p3y,p3z) = p3_pos;
    
    Point3D p1;
    Point3D p2;
    Point3D p3;
    p1.x = p1x;
    p1.y = p1y;
    p1.z = p1z;
    p1.r = r;
    p1.g = g;
    p1.b = b;
    p1.a = a;
    p1.size = 0.005;
    
    p2.x = p2x;
    p2.y = p2y;
    p2.z = p2z;
    p2.r = r;
    p2.g = g;
    p2.b = b;
    p2.a = a;
    p2.size = 0.005;
    
    p3.x = p3x;
    p3.y = p3y;
    p3.z = p3z;
    p3.r = r;
    p3.g = g;
    p3.b = b;
    p3.a = a;
    p3.size = 0.005;
    
    new_triangle.point1 = p1;
    new_triangle.point2 = p2;
    new_triangle.point3 = p3;
    
    return new_triangle;
};

std::vector<Triangle3D> create_basic_cube(std::tuple<double,double,double> pos, std::tuple<double,double,double> size, std::tuple<int,int,int,double> col){
    
    std::vector<Triangle3D> new_triangles;
    
    std::vector<std::tuple<double,double,double>> corners;
    
    //cube is positioned from bottom left front at 0 to top right back at 1
    
    double x,y,z;
    std::tie(x,y,z) = pos;
    double w,h,d;
    std::tie(w,h,d) = size;
    double x2 = x+w;
    double y2 = y+h;
    double z2 = z+d;
    
    corners.push_back(std::tuple(x,y,z));
    corners.push_back(std::tuple(x,y,z2));
    corners.push_back(std::tuple(x,y2,z));
    corners.push_back(std::tuple(x,y2,z2));
    
    corners.push_back(std::tuple(x2,y,z));
    corners.push_back(std::tuple(x2,y,z2));
    corners.push_back(std::tuple(x2,y2,z));
    corners.push_back(std::tuple(x2,y2,z2));
    
    //top
    new_triangles.push_back(create_basic_tri(corners[2],corners[3],corners[6], col));
    new_triangles.push_back(create_basic_tri(corners[6],corners[3],corners[7], col));
    //bottom
    new_triangles.push_back(create_basic_tri(corners[0],corners[4],corners[1], col));
    new_triangles.push_back(create_basic_tri(corners[1],corners[4],corners[5], col));
    //left
    new_triangles.push_back(create_basic_tri(corners[0],corners[1],corners[2], col));
    new_triangles.push_back(create_basic_tri(corners[2],corners[1],corners[3], col));
    //right
    new_triangles.push_back(create_basic_tri(corners[4],corners[6],corners[5], col));
    new_triangles.push_back(create_basic_tri(corners[5],corners[6],corners[7], col));
    //front
    new_triangles.push_back(create_basic_tri(corners[0],corners[2],corners[4], col));
    new_triangles.push_back(create_basic_tri(corners[4],corners[2],corners[6], col));
    //back
    new_triangles.push_back(create_basic_tri(corners[1],corners[5],corners[3], col));
    new_triangles.push_back(create_basic_tri(corners[3],corners[5],corners[7], col));
    
    return new_triangles;
};

std::vector<Triangle3D> create_basic_torus(std::tuple<double,double,double> pos, std::tuple<double,double,double> size, std::tuple<int,int,int,double> col){
    
    int ring_segments = 10;
    int tube_segments = 6;
    double r;
    double R;
    double scale;
    std::tie(r,R,scale) = size;
    
    double px, py, pz;
    std::tie(px, py, pz) = pos;
    
    std::vector<std::tuple<double,double,double>> vertices;
    
    for (int i = 0; i<ring_segments; i++) {
        double u = 2.0 * PI * i / ring_segments;

        for (int j = 0; j<tube_segments; j++) {
            double v = 2.0 * PI * j / tube_segments;

            double x = (R + r * std::cos(v)) * std::cos(u);
            double y = (R + r * std::cos(v)) * std::sin(u);
            double z = r * std::sin(v);
            
            x = x*scale + px;
            y = y*scale + py;
            z = z*scale + pz;

            vertices.push_back({x,y,z});
        }
    }
    
    
    std::vector<Triangle3D> tris;

    for (int i = 0; i<ring_segments; i++) {
        int nextI = (i + 1) % ring_segments;

        for (int j = 0; j<tube_segments; j++) {
            int nextJ = (j + 1) % tube_segments;

            int a = i * tube_segments + j;
            int b = nextI * tube_segments + j;
            int c = nextI * tube_segments + nextJ;
            int d = i * tube_segments + nextJ;
            
            

            tris.push_back(
                create_basic_tri(
                    vertices[a],
                    vertices[b],
                    vertices[c],
                    random_col(col)
                )
            );

            tris.push_back(
                create_basic_tri(
                    vertices[a],
                    vertices[c],
                    vertices[d],
                    random_col(col)
                )
            );
        }
    }
    
    
    return tris;
    
    
    
}





int render_2d_RECT(int x, int y, int w, int h, std::tuple<int,int,int> col){
    int r;
    int g;
    int b;
    std::tie(r,g,b) = col;
    for (int xpos=x;xpos<x+w;xpos++){
        for (int ypos=y;ypos<y+h;ypos++){
            WINDOWBUFFER.drawUI(xpos,ypos,r,g,b);
        }   
    }
    
    return 0;
}



int renderUI(){
    if (!DEBUG_UI_ENABLED) {
        return 0;
    }
    /*for (int x=0;x<100;x++){
        for (int y=0;y<20;y++){
            WINDOWBUFFER.drawUI(x,y,255,255,255);
        }   
    }*/
    render_2d_RECT(0,0,100,20,std::tuple(255,255,255));
    
    return 0;
}

bool NO_XRAY = true;
bool move_mode = false;
uint64_t selected_mesh = 0;

struct RenderProfile {
    static constexpr int STAGE_COUNT = 6;
    const char* stage_names[STAGE_COUNT] = {
        "mesh/triangle cull",
        "triangle pass",
        "point-cluster pass",
        "line pass",
        "point pass",
        "UI/transparency"
    };
    double stage_ms[STAGE_COUNT] = {};
    uint64_t frames = 0;
    uint64_t total_meshes = 0;
    uint64_t visible_meshes = 0;
    uint64_t total_triangles = 0;
    uint64_t visible_triangles = 0;
    uint64_t point_clusters = 0;
    uint64_t visible_lines = 0;
    uint64_t visible_points = 0;
    uint64_t raster_triangles = 0;
    uint64_t raster_subtriangles = 0;
    uint64_t raster_span_pixels = 0;
    uint64_t raster_depth_tests = 0;
    uint64_t raster_depth_passes = 0;
    uint64_t grid_candidates = 0;
    uint64_t area_buckets[5] = {};
    double band_build_ms = 0.0;
    double band_total_ms = 0.0;
    double band_ms[RASTER_BAND_COUNT] = {};
    uint64_t band_work[RASTER_BAND_COUNT] = {};
    std::chrono::steady_clock::time_point report_start = std::chrono::steady_clock::now();
};

RenderProfile RENDER_PROFILE;

void report_render_profile(uint64_t visible_meshes,
                           uint64_t visible_triangles,
                           uint64_t point_clusters,
                           uint64_t visible_lines,
                           uint64_t visible_points)
{
    RENDER_PROFILE.frames++;
    RENDER_PROFILE.total_meshes += meshes.size();
    RENDER_PROFILE.visible_meshes += visible_meshes;
    RENDER_PROFILE.total_triangles += triangles.size();
    RENDER_PROFILE.visible_triangles += visible_triangles;
    RENDER_PROFILE.point_clusters += point_clusters;
    RENDER_PROFILE.visible_lines += visible_lines;
    RENDER_PROFILE.visible_points += visible_points;

    const auto now = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(now - RENDER_PROFILE.report_start).count();
    if (elapsed < 1.0) {
        return;
    }

    const double frame_count = static_cast<double>(RENDER_PROFILE.frames);
    std::cout << std::fixed << std::setprecision(2)
              << "raster: frames=" << RENDER_PROFILE.frames
              << " setup=" << RENDER_PROFILE.stage_ms[0] / frame_count << " ms"
              << " draw=" << RENDER_PROFILE.stage_ms[1] / frame_count << " ms"
              << " triangles=" << RENDER_PROFILE.raster_triangles / frame_count
              << " subtriangles=" << RENDER_PROFILE.raster_subtriangles / frame_count
              << " grid_candidates=" << RENDER_PROFILE.grid_candidates / frame_count
              << " area_buckets=" << RENDER_PROFILE.area_buckets[0] / frame_count
              << "/" << RENDER_PROFILE.area_buckets[1] / frame_count
              << "/" << RENDER_PROFILE.area_buckets[2] / frame_count
              << "/" << RENDER_PROFILE.area_buckets[3] / frame_count
              << "/" << RENDER_PROFILE.area_buckets[4] / frame_count
              << " span_pixels=" << RENDER_PROFILE.raster_span_pixels / frame_count
              << " depth_tests=" << RENDER_PROFILE.raster_depth_tests / frame_count
              << " writes=" << RENDER_PROFILE.raster_depth_passes / frame_count
              << " band_build=" << RENDER_PROFILE.band_build_ms / frame_count << " ms"
              << " bands=" << RENDER_PROFILE.band_total_ms / frame_count << " ms"
              << " band_ms=";
    for (int band = 0; band < RASTER_BAND_COUNT; ++band) {
        if (band != 0) std::cout << "/";
        std::cout << RENDER_PROFILE.band_ms[band] / frame_count;
    }
    std::cout << " band_work=";
    for (int band = 0; band < RASTER_BAND_COUNT; ++band) {
        if (band != 0) std::cout << "/";
        std::cout << RENDER_PROFILE.band_work[band] / frame_count;
    }
    std::cout << "\n"
              << "setup-detail: render_list=" << SETUP_PROFILE.render_list_ms / frame_count << " ms"
              << " grid=" << SETUP_PROFILE.grid_ms / frame_count << " ms"
              << " worker_setup=" << SETUP_PROFILE.worker_setup_ms / frame_count << " ms"
              << " worker_wait=" << SETUP_PROFILE.worker_wait_ms / frame_count << " ms"
              << " merge=" << SETUP_PROFILE.merge_ms / frame_count << " ms"
              << " full_rebuilds=" << SETUP_PROFILE.render_list_full_rebuilds / frame_count
              << " dirty_items=" << SETUP_PROFILE.render_list_dirty_items / frame_count
              << " grid_rebuilds=" << SETUP_PROFILE.grid_rebuilds / frame_count
              << " grid_dirty_meshes=" << SETUP_PROFILE.grid_dirty_meshes / frame_count
              << " grid_unchanged_meshes=" << SETUP_PROFILE.grid_unchanged_meshes / frame_count
              << " candidates=" << SETUP_PROFILE.candidate_meshes / frame_count
              << " candidate_triangles=" << SETUP_PROFILE.candidate_triangles / frame_count
              << " prepared=" << SETUP_PROFILE.prepared_triangles / frame_count
              << " visible=" << SETUP_PROFILE.visible_triangles / frame_count
              << " band_assignments=" << SETUP_PROFILE.band_assignments / frame_count
              << "\n";

    RENDER_PROFILE = RenderProfile{};
    RENDER_PROFILE.report_start = now;
    SETUP_PROFILE = SetupProfile{};
}

struct MeshSpatialGrid {
    static constexpr double CELL_SIZE = 4.0;

    struct Cell {
        int x = 0;
        int y = 0;
        int z = 0;
        double radius = 0.0;
        std::vector<int> mesh_ids;
    };

    uint64_t generation = UINT64_MAX;
    std::unordered_map<uint64_t, size_t> cell_lookup;
    std::vector<Cell> cells;
    std::vector<std::vector<uint64_t>> mesh_cell_keys;

    static int coordinate(double value)
    {
        return static_cast<int>(std::floor(value / CELL_SIZE));
    }

    static uint64_t key(int x, int y, int z)
    {
        // Bias signed cell coordinates into a stable 21-bit packed key.
        constexpr uint64_t BIAS = 1u << 20;
        return (static_cast<uint64_t>(x + BIAS) << 42) |
               (static_cast<uint64_t>(y + BIAS) << 21) |
               static_cast<uint64_t>(z + BIAS);
    }

    void add_mesh(int mesh_id)
    {
        const Mesh3D& mesh = meshes[mesh_id];
        const double radius = mesh.furthest_point_radius * mesh.scale;
        const int min_x = coordinate(mesh.centre_position.x - radius);
        const int max_x = coordinate(mesh.centre_position.x + radius);
        const int min_y = coordinate(mesh.centre_position.y - radius);
        const int max_y = coordinate(mesh.centre_position.y + radius);
        const int min_z = coordinate(mesh.centre_position.z - radius);
        const int max_z = coordinate(mesh.centre_position.z + radius);

        for (int z = min_z; z <= max_z; ++z) {
            for (int y = min_y; y <= max_y; ++y) {
                for (int x = min_x; x <= max_x; ++x) {
                    const uint64_t cell_key = key(x, y, z);
                    auto [it, inserted] = cell_lookup.emplace(cell_key, cells.size());
                    if (inserted) {
                        Cell cell;
                        cell.x = x;
                        cell.y = y;
                        cell.z = z;
                        cell.radius = CELL_SIZE * std::sqrt(3.0) * 0.5 + radius;
                        cells.push_back(std::move(cell));
                    }
                    Cell& cell = cells[it->second];
                    cell.radius = std::max(cell.radius,
                        CELL_SIZE * std::sqrt(3.0) * 0.5 + radius);
                    cell.mesh_ids.push_back(mesh_id);
                    mesh_cell_keys[mesh_id].push_back(cell_key);
                }
            }
        }
    }

    void remove_mesh(int mesh_id)
    {
        for (uint64_t cell_key : mesh_cell_keys[mesh_id]) {
            auto it = cell_lookup.find(cell_key);
            if (it == cell_lookup.end()) {
                continue;
            }
            Cell& cell = cells[it->second];
            cell.mesh_ids.erase(
                std::remove(cell.mesh_ids.begin(), cell.mesh_ids.end(), mesh_id),
                cell.mesh_ids.end());
        }
        mesh_cell_keys[mesh_id].clear();
    }

    void rebuild()
    {
        ++SETUP_PROFILE.grid_rebuilds;
        cell_lookup.clear();
        cells.clear();
        mesh_cell_keys.clear();
        mesh_cell_keys.resize(meshes.size());

        for (int mesh_id = 0; mesh_id < static_cast<int>(meshes.size()); ++mesh_id) {
            add_mesh(mesh_id);
        }

        generation = mesh_scene_generation;
    }

    void update_dirty_meshes()
    {
        if (generation == UINT64_MAX || mesh_cell_keys.size() != meshes.size()) {
            rebuild();
            return;
        }
        for (int mesh_id : mesh_scene_dirty_ids) {
            ++SETUP_PROFILE.grid_dirty_meshes;
            const Mesh3D& mesh = meshes[mesh_id];
            const double radius = mesh.furthest_point_radius * mesh.scale;
            const int min_x = coordinate(mesh.centre_position.x - radius);
            const int max_x = coordinate(mesh.centre_position.x + radius);
            const int min_y = coordinate(mesh.centre_position.y - radius);
            const int max_y = coordinate(mesh.centre_position.y + radius);
            const int min_z = coordinate(mesh.centre_position.z - radius);
            const int max_z = coordinate(mesh.centre_position.z + radius);
            std::vector<uint64_t> new_keys;
            new_keys.reserve(static_cast<size_t>(max_x - min_x + 1) *
                             static_cast<size_t>(max_y - min_y + 1) *
                             static_cast<size_t>(max_z - min_z + 1));
            for (int z = min_z; z <= max_z; ++z) {
                for (int y = min_y; y <= max_y; ++y) {
                    for (int x = min_x; x <= max_x; ++x) {
                        new_keys.push_back(key(x, y, z));
                    }
                }
            }
            if (new_keys == mesh_cell_keys[mesh_id]) {
                ++SETUP_PROFILE.grid_unchanged_meshes;
                for (uint64_t cell_key : new_keys) {
                    auto it = cell_lookup.find(cell_key);
                    if (it != cell_lookup.end()) {
                        cells[it->second].radius = std::max(
                            cells[it->second].radius,
                            CELL_SIZE * std::sqrt(3.0) * 0.5 + radius);
                    }
                }
                continue;
            }
            remove_mesh(mesh_id);
            add_mesh(mesh_id);
        }
        generation = mesh_scene_generation;
    }

    static bool sphere_may_be_visible(const Vec3& centre, double radius)
    {
        const Vec3 camera = worldToCameraMatrix(
            centre, CAMERA3D.position, CAMERA3D.viewRot);

        if (camera.z + radius <= CAMERA3D.nearPlane) {
            return false;
        }

        const double depth = std::max(camera.z, CAMERA3D.nearPlane);
        const double projected_radius =
            radius * CAMERA3D.f * half_W / depth;
        const double screen_x =
            (camera.x * CAMERA3D.f / depth + 1.0) * half_W;
        const double screen_y =
            (camera.y * CAMERA3D.f / depth + 1.0) * half_H;

        return !(screen_x + projected_radius < 0 ||
                 screen_x - projected_radius >= WIDTH ||
                 screen_y + projected_radius < 0 ||
                 screen_y - projected_radius >= HEIGHT);
    }

    void collect_candidates(std::vector<int>& candidates)
    {
        if (generation != mesh_scene_generation) {
            if (mesh_scene_dirty_ids.empty()) {
                rebuild();
            } else {
                update_dirty_meshes();
                mesh_scene_dirty_ids.clear();
            }
        }

        candidates.clear();
        candidates.reserve(meshes.size());
        std::vector<uint8_t> seen(meshes.size(), 0);

        for (const Cell& cell : cells) {
            const Vec3 centre{
                (cell.x + 0.5) * CELL_SIZE,
                (cell.y + 0.5) * CELL_SIZE,
                (cell.z + 0.5) * CELL_SIZE};
            if (!sphere_may_be_visible(centre, cell.radius)) {
                continue;
            }

            for (int mesh_id : cell.mesh_ids) {
                if (!seen[mesh_id]) {
                    seen[mesh_id] = 1;
                    candidates.push_back(mesh_id);
                }
            }
        }
    }
};


int renderScene(){
    
    
    auto before = std::chrono::high_resolution_clock::now();
    auto after = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double>(after - before).count(); 
    
    
    //CAMERA3D.position = {3.62318, 3.53105, 1.92564};
    //std::cout<<CAMERA3D.position.x<<" "<<CAMERA3D.position.y<<" "<<CAMERA3D.position.z<<"\n";
    
    CAMERA3D.viewRot = buildViewRotationMatrix(CAMERA3D.orientation);

    auto profile_stage_start = std::chrono::steady_clock::now();
    auto record_profile_stage = [&](int stage) {
        const auto now = std::chrono::steady_clock::now();
        RENDER_PROFILE.stage_ms[stage] +=
            std::chrono::duration<double, std::milli>(now - profile_stage_start).count();
        profile_stage_start = now;
    };
    
    
    // Reuse scratch storage between frames. All worker jobs are joined before
    // renderScene returns, so these buffers are safe to reuse.
    static std::vector<Point3D> temp_mesh_points;
    static std::vector<std::vector<int>> invisiblePerThread_meshes(THREAD_COUNT);
    static std::vector<std::vector<int>> visiblePerThread_triangle_points(THREAD_COUNT);
    static std::vector<std::vector<int>> visiblePerThread_triangle_indexes(THREAD_COUNT);
    static std::vector<Point3D*> temp_triangle_points;
    static std::vector<std::vector<Point3D*>> visiblePerThread_clustpoints(THREAD_COUNT);
    static std::vector<int> transparent_tris_indexes;
    static std::vector<std::vector<int>> transparentPerThread_triangles(THREAD_COUNT);
    static std::vector<WorkerRasterBins> raster_bins(THREAD_COUNT);
    static std::vector<int> transparent_point_clusters_indexes;
    static std::vector<std::vector<Line3D*>> visiblePerThread_lines(THREAD_COUNT);
    static std::vector<Line3D> accumulate_merge_lines(THREAD_COUNT);
    static std::vector<std::vector<Point3D*>> visiblePerThread_points(THREAD_COUNT);
    static std::vector<int> transparent_points_indexes;
    static std::vector<int> candidate_meshes;
    static MeshSpatialGrid spatial_grid;
    static std::vector<uint64_t> worker_candidate_triangles(THREAD_COUNT);
    static std::vector<uint64_t> worker_prepared_triangles(THREAD_COUNT);
    static std::vector<uint64_t> worker_visible_triangles(THREAD_COUNT);
    static uint64_t cached_setup_generation = UINT64_MAX;
    static uint64_t cached_setup_camera_revision = UINT64_MAX;

    const auto grid_start = std::chrono::steady_clock::now();
    temp_triangle_points.clear();
    transparent_point_clusters_indexes.clear();
    transparent_points_indexes.clear();
    spatial_grid.collect_candidates(candidate_meshes);
    SETUP_PROFILE.grid_ms += std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - grid_start).count();
#if ENABLE_RASTER_PROFILING
    RENDER_PROFILE.grid_candidates += candidate_meshes.size();
#endif
    SETUP_PROFILE.candidate_meshes += candidate_meshes.size();
    const bool reuse_setup = cached_setup_generation == mesh_scene_generation &&
                             cached_setup_camera_revision == camera_projection_revision;
    if (!reuse_setup) {
        temp_mesh_points.clear();
        transparent_tris_indexes.clear();
        for (int t = 0; t < int(THREAD_COUNT); ++t) {
            worker_candidate_triangles[t] = 0;
            worker_prepared_triangles[t] = 0;
            worker_visible_triangles[t] = 0;
            invisiblePerThread_meshes[t].clear();
            visiblePerThread_triangle_points[t].clear();
            visiblePerThread_triangle_indexes[t].clear();
            transparentPerThread_triangles[t].clear();
            raster_bins[t].opaque_triangles = 0;
            raster_bins[t].raster_subtriangles = 0;
            raster_bins[t].records.clear();
            for (auto& band : raster_bins[t].bands) {
                band.clear();
            }
        }
    }

    // These buffers are produced by later per-frame passes and must not be
    // retained when the visibility/binning setup is reused.
    for (int t = 0; t < int(THREAD_COUNT); ++t) {
        visiblePerThread_clustpoints[t].clear();
        visiblePerThread_lines[t].clear();
        visiblePerThread_points[t].clear();
        accumulate_merge_lines[t] = Line3D{};
    }

    auto& scratch_invisible_meshes = invisiblePerThread_meshes;
    auto& scratch_triangle_points = visiblePerThread_triangle_points;
    auto& scratch_triangle_indexes = visiblePerThread_triangle_indexes;
    auto& scratch_cluster_points = visiblePerThread_clustpoints;
    auto& scratch_temp_points = temp_triangle_points;
    auto& scratch_lines = visiblePerThread_lines;
    auto& scratch_merge_lines = accumulate_merge_lines;
    auto& scratch_points = visiblePerThread_points;
    
    if (!reuse_setup) {
    const auto worker_setup_start = std::chrono::steady_clock::now();
    int chunkSizeMeshes = candidate_meshes.size() / THREAD_COUNT;
    for (int m = 0; m < int(THREAD_COUNT); ++m) { 
        int start = m * chunkSizeMeshes; 
        int end = (m == int(THREAD_COUNT) - 1) ? candidate_meshes.size() : start + chunkSizeMeshes; 
        
        pool.enqueue([=, &scratch_invisible_meshes, &scratch_triangle_points,
                      &scratch_triangle_indexes]() {
            std::vector<int>& local_invisible_meshes = scratch_invisible_meshes[m];
            
            std::vector<int>& local_point_clusters = scratch_triangle_points[m];
            std::vector<int>& local_indexes = scratch_triangle_indexes[m];
            std::vector<int>& local_transparent = transparentPerThread_triangles[m];
            WorkerRasterBins& local_bins = raster_bins[m];
            

            for (int candidate = start; candidate < end; ++candidate) {
                const int i = candidate_meshes[candidate];
                Mesh3D* mesh = &meshes[i];
                mesh->mesh_ID = i;
                if (!mesh->is_mesh_radius_visible()) {
                    // A false visibility result can mean either "tiny" or
                    // "off-screen". Only the tiny case should become a
                    // point cluster; off-screen meshes must be discarded.
                    if (mesh->use_point_cluster) {
                        local_invisible_meshes.push_back(i);
                    }
                }else{
                    const int triangle_start = mesh->start_index;
                    const int triangle_end = mesh->end_index;
                    worker_candidate_triangles[m] += static_cast<uint64_t>(
                        triangle_end - triangle_start + 1);
                    for (int curr_index = triangle_start;
                         curr_index <= triangle_end;
                         curr_index++){
                        
                        Triangle3D* tri = &triangles[curr_index];
                        tri->ID = curr_index;
                        
                        if (tri->prepared_world_revision != mesh->world_revision ||
                            tri->prepared_camera_revision != camera_projection_revision) {
                            tri->load_render();
                            ++worker_prepared_triangles[m];
                            tri->prepared_world_revision = mesh->world_revision;
                            tri->prepared_camera_revision = camera_projection_revision;
                        }
                        if (tri->visible) {
                            ++worker_visible_triangles[m];
                            if (tri->is_point_cluster){  //potentially convert into a point if small enough
                                local_point_clusters.push_back(curr_index);
                            }else{
                                local_indexes.push_back(curr_index);
                                if (tri->get_transparency()) {
                                    ++local_bins.opaque_triangles;
                                    local_bins.raster_subtriangles += tri->rstr_count;
                                    const int top_y = std::clamp(tri->top_y, 0, HEIGHT - 1);
                                    const int bottom_y = std::clamp(tri->bottom_y, 1, HEIGHT);
                                    const int first_band = top_y / RASTER_BAND_HEIGHT;
                                    const int last_band = std::min(
                                        RASTER_BAND_COUNT - 1,
                                        (bottom_y - 1) / RASTER_BAND_HEIGHT);
                                    if (tri->filled && !tri->textured) {
                                        for (int subtriangle = 0;
                                             subtriangle < tri->rstr_count;
                                             ++subtriangle) {
                                            const rastered_Tri& source =
                                                tri->rastered_tris[subtriangle];
                                            const int record_index =
                                                static_cast<int>(local_bins.records.size());
                                            local_bins.records.push_back(RasterRec{
                                                source.dm1, source.dm2, source.dm3,
                                                source.starting_y, source.starting_x,
                                                source.intermediate_y, source.intermediate_x,
                                                source.ending_y, source.ending_x,
                                                source.cross,
                                                source.point_A, source.point_B, source.point_C,
                                                source.col_A, source.col_B, source.col_C
                                            });
                                            const BandRasterWork work{
                                                curr_index, record_index};
                                            for (int band = first_band;
                                                 band <= last_band;
                                                 ++band) {
                                                local_bins.bands[band].push_back(work);
                                            }
                                        }
                                    } else {
                                        const BandRasterWork work{curr_index, -1};
                                        for (int band = first_band;
                                             band <= last_band;
                                             ++band) {
                                            local_bins.bands[band].push_back(work);
                                        }
                                    }
                                } else {
                                    local_transparent.push_back(curr_index);
                                }
                            }
                        }
                        
                    }
                }
            }
        }); 
    }
    SETUP_PROFILE.worker_setup_ms += std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - worker_setup_start).count();
    const auto worker_wait_start = std::chrono::steady_clock::now();
    pool.wait(); 
    SETUP_PROFILE.worker_wait_ms += std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - worker_wait_start).count();
    for (int m = 0; m < int(THREAD_COUNT); ++m) {
        SETUP_PROFILE.candidate_triangles += worker_candidate_triangles[m];
        SETUP_PROFILE.prepared_triangles += worker_prepared_triangles[m];
        SETUP_PROFILE.visible_triangles += worker_visible_triangles[m];
        for (const auto& band : raster_bins[m].bands) {
            SETUP_PROFILE.band_assignments += band.size();
        }
    }
    
    const auto merge_start = std::chrono::steady_clock::now();
    for (int m = 0; m < int(THREAD_COUNT); ++m) {
        for (int inv_mesh_ID : invisiblePerThread_meshes[m]) {
            Mesh3D& inv_mesh = meshes[inv_mesh_ID];
            
            Point3D mesh_clust;
            mesh_clust.ID = inv_mesh_ID;
            mesh_clust.x = inv_mesh.centre_position.x;
            mesh_clust.y = inv_mesh.centre_position.y;
            mesh_clust.z = inv_mesh.centre_position.z;
            // size is normalized here because Point3D::load_render converts
            // no_resize sizes to pixels using WIDTH / 20.
            mesh_clust.size = inv_mesh.world_radius * inv_mesh.screen_radius * 20.0 / WIDTH;
            mesh_clust.no_resize = true;
            std::tie(mesh_clust.r,mesh_clust.g,mesh_clust.b,mesh_clust.a) = inv_mesh.average_col;
            temp_mesh_points.push_back(mesh_clust);
        }
    }
    SETUP_PROFILE.merge_ms += std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - merge_start).count();
    cached_setup_generation = mesh_scene_generation;
    cached_setup_camera_revision = camera_projection_revision;
    }
    record_profile_stage(0);
    
    
    
    
    int number_of_triangles = 0;
    uint64_t raster_subtriangles = 0;
#if ENABLE_RASTER_PROFILING
    RASTER_COUNTERS.active = true;
#endif

    const auto band_build_start = std::chrono::steady_clock::now();
    for (int m = 0; m < int(THREAD_COUNT); ++m) {
        number_of_triangles += static_cast<int>(raster_bins[m].opaque_triangles);
        raster_subtriangles += raster_bins[m].raster_subtriangles;
        if (!reuse_setup) {
            transparent_tris_indexes.insert(
                transparent_tris_indexes.end(),
                transparentPerThread_triangles[m].begin(),
                transparentPerThread_triangles[m].end());
        }
    }
    
    const auto band_build_end = std::chrono::steady_clock::now();
#if ENABLE_RASTER_PROFILING
    RENDER_PROFILE.band_build_ms +=
        std::chrono::duration<double, std::milli>(band_build_end - band_build_start).count();
#endif

    std::vector<RasterCounters> band_counters(RASTER_BAND_COUNT);
    double band_ms[RASTER_BAND_COUNT] = {};
    uint64_t band_work_counts[RASTER_BAND_COUNT] = {};
    const auto band_total_start = std::chrono::steady_clock::now();
    std::atomic<int> next_band{0};
    for (unsigned int worker = 0; worker < THREAD_COUNT; ++worker) {
        pool.enqueue([&]() {
            for (int band = next_band.fetch_add(1, std::memory_order_relaxed);
                 band < RASTER_BAND_COUNT;
                 band = next_band.fetch_add(1, std::memory_order_relaxed)) {
                const auto band_start = std::chrono::steady_clock::now();
                band_work_counts[band] = 0;
#if ENABLE_RASTER_PROFILING
                band_counters[band].active = true;
                ACTIVE_RASTER_COUNTERS = &band_counters[band];
#endif
                const int row_lo = band * RASTER_BAND_HEIGHT;
                const int row_hi = std::min(HEIGHT, row_lo + RASTER_BAND_HEIGHT);
                for (int worker = 0; worker < int(THREAD_COUNT); ++worker) {
                    const auto& work_list = raster_bins[worker].bands[band];
                    band_work_counts[band] += work_list.size();
                    for (const BandRasterWork& work : work_list) {
                        if (work.raster_record_index >= 0) {
                            RasterRec& record =
                                raster_bins[worker].records[work.raster_record_index];
                            WINDOWBUFFER.drawTriangle(
                                record.dm1, record.dm2, record.dm3,
                                record.starting_y, record.starting_x,
                                record.intermediate_y, record.intermediate_x,
                                record.ending_y, record.ending_x,
                                record.cross, row_lo, row_hi,
                                record.point_A, record.col_A, 1.0,
                                record.point_B, record.col_B, 1.0,
                                record.point_C, record.col_C, 1.0);
                        } else {
                            triangles[work.triangle_id].render(row_lo, row_hi);
                        }
                    }
                }
#if ENABLE_RASTER_PROFILING
                ACTIVE_RASTER_COUNTERS = nullptr;
                band_counters[band].active = false;
#endif
                const auto band_end = std::chrono::steady_clock::now();
                band_ms[band] =
                    std::chrono::duration<double, std::milli>(band_end - band_start).count();
            }
        });
    }
    pool.wait();
    const auto band_total_end = std::chrono::steady_clock::now();
    const double band_total_ms =
        std::chrono::duration<double, std::milli>(band_total_end - band_total_start).count();

#if ENABLE_RASTER_PROFILING
    RENDER_PROFILE.band_total_ms += band_total_ms;
    for (int band = 0; band < RASTER_BAND_COUNT; ++band) {
        RENDER_PROFILE.band_ms[band] += band_ms[band];
        RENDER_PROFILE.band_work[band] += band_work_counts[band];
    }
    for (const RasterCounters& counters : band_counters) {
        RASTER_COUNTERS.span_pixels += counters.span_pixels;
        RASTER_COUNTERS.depth_tests += counters.depth_tests;
        RASTER_COUNTERS.depth_passes += counters.depth_passes;
        for (int i = 0; i < 5; ++i) {
            RASTER_COUNTERS.triangle_area_buckets[i] += counters.triangle_area_buckets[i];
        }
    }
    RASTER_COUNTERS.active = false;
    RENDER_PROFILE.raster_triangles += number_of_triangles;
    RENDER_PROFILE.raster_subtriangles += raster_subtriangles;
    RENDER_PROFILE.raster_span_pixels += RASTER_COUNTERS.span_pixels;
    RENDER_PROFILE.raster_depth_tests += RASTER_COUNTERS.depth_tests;
    RENDER_PROFILE.raster_depth_passes += RASTER_COUNTERS.depth_passes;
    for (int i = 0; i < 5; ++i) {
        RENDER_PROFILE.area_buckets[i] += RASTER_COUNTERS.triangle_area_buckets[i];
    }
    RASTER_COUNTERS.span_pixels = 0;
    RASTER_COUNTERS.depth_tests = 0;
    RASTER_COUNTERS.depth_passes = 0;
    std::fill(std::begin(RASTER_COUNTERS.triangle_area_buckets),
              std::end(RASTER_COUNTERS.triangle_area_buckets), 0);
#endif
    record_profile_stage(1);
    
    
    //std::cout<<"mc size :"<<temp_mesh_points.size()<<"\n";
    for (Point3D& mesh_clust : temp_mesh_points){
        temp_triangle_points.push_back(&mesh_clust);
    }
    
    
    int number_of_point_clusters = static_cast<int>(temp_mesh_points.size());
    for (int t = 0; t < int(THREAD_COUNT); ++t) {
        number_of_point_clusters+= int(visiblePerThread_triangle_points[t].size());
        for (int& ptc : visiblePerThread_triangle_points[t]) {
            temp_triangle_points.push_back(&triangles[ptc].point1);
            temp_triangle_points.push_back(&triangles[ptc].point2);
            temp_triangle_points.push_back(&triangles[ptc].point3);
        }
    }
    record_profile_stage(2);
    
    
     before = std::chrono::high_resolution_clock::now();
    
    
    
     after = std::chrono::high_resolution_clock::now();
     elapsed = std::chrono::duration<double>(after - before).count(); 
    //std::cout<<"B ";
    //std::cout<<" Tload: "<<elapsed<<" |";
    
    
     before = std::chrono::high_resolution_clock::now();    
    
    
    int chunkSize_clustPoints = temp_triangle_points.size() / THREAD_COUNT;
    for (int t = 0; t < int(THREAD_COUNT); ++t) { 
        int start = t * chunkSize_clustPoints; 
        int end = (t == int(THREAD_COUNT) - 1) ? temp_triangle_points.size() : start + chunkSize_clustPoints; 
        
        pool.enqueue([=, &scratch_cluster_points, &scratch_temp_points]() {
            std::vector<Point3D*>& local = scratch_cluster_points[t];

            for (int i = start; i < end; ++i) {
                Point3D* p = scratch_temp_points[i];
                p->ID = i;
                p->load_render();
                if (p->visible == 1) {
                    if (p->sizePixels <=2 and p->a==1){
                        p->quick_render();
                    }else{
                        scratch_temp_points[i] = p;
                        local.push_back(scratch_temp_points[i]);
                    }
                }
            }
        }); 
    }
    pool.wait(); 
    
    
    for (int t = 0; t < int(THREAD_COUNT); ++t) {
        for (Point3D* p : visiblePerThread_clustpoints[t]) {
            if (p->a==1){
                p->render();
            }else{
                transparent_point_clusters_indexes.push_back(p->ID);
            }
        }
    }
    
     after = std::chrono::high_resolution_clock::now();
     elapsed = std::chrono::duration<double>(after - before).count(); 
    //std::cout<<" clusters: "<<elapsed<<" |"<<number_of_point_clusters<<" |";
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
      before = std::chrono::high_resolution_clock::now();
    
    /*
    for(Line3D &l : lines){
        l.load_render();
    }*/
    
    int chunkSizeLines = lines.size() / THREAD_COUNT;
    for (int t = 0; t < int(THREAD_COUNT); ++t) { 
        int start = t * chunkSizeLines; 
        int end = (t == int(THREAD_COUNT) - 1) ? lines.size() : start + chunkSizeLines; 
        
        pool.enqueue([=, &scratch_lines, &scratch_merge_lines]() {
            std::vector<Line3D*>& local = scratch_lines[t];
            Line3D& accumulate_merge_line = scratch_merge_lines[t];

            for (int i = start; i < end; ++i) {
                Line3D l = lines[i]; //fast local copy
                l.load_render();
                if (l.visible == 1) {
                    if (l.skip_size>1){ 
                        accumulate_merge_line.merge(l.pixel_locations);
                    }else{
                        lines[i] = l; //load prerender
                        local.push_back(&lines[i]); //pass original
                    }
                }
            }
        }); 
    } 
    
    pool.wait(); 
    
    for (Line3D& acc_line : accumulate_merge_lines){
        acc_line.in_bounds = true;
        acc_line.render();
    }
    
     after = std::chrono::high_resolution_clock::now();
     elapsed = std::chrono::duration<double>(after - before).count(); 
    
    int number_of_lines = 0;
    
    for (int t = 0; t < int(THREAD_COUNT); ++t) {
        number_of_lines+= int(visiblePerThread_lines[t].size());
        for (Line3D* l : visiblePerThread_lines[t]) {
            l->render();
        }
    }
    
    record_profile_stage(3);
    //std::cout<<" | lines: "<<number_of_lines<<" load: "<<elapsed<<" |";
    
     after = std::chrono::high_resolution_clock::now();
     elapsed = std::chrono::duration<double>(after - before).count(); 
    //std::cout<<" render: "<<elapsed;
    
    
    
    //----render points
      before = std::chrono::high_resolution_clock::now();
    
    int chunkSizePoints = points.size() / THREAD_COUNT;
    for (int t = 0; t < int(THREAD_COUNT); ++t) { 
        int start = t * chunkSizePoints; 
        int end = (t == int(THREAD_COUNT) - 1) ? points.size() : start + chunkSizePoints; 
        
        pool.enqueue([=, &scratch_points]() {
            std::vector<Point3D*>& local = scratch_points[t];

            for (int i = start; i < end; ++i) {
                Point3D p = points[i]; //fast local copy
                p.load_render();
                p.ID = i;
                if (p.visible == 1) {
                    points[i] = p; //load prerender
                    local.push_back(&points[i]); //pass original
                }
            }
        }); 
    } 
    
    pool.wait(); 
    
     after = std::chrono::high_resolution_clock::now();
    
     elapsed = std::chrono::duration<double>(after - before).count(); 
    
    //std::cout<<" points: "<<elapsed<<" ";
    
    before = std::chrono::high_resolution_clock::now();

    int number_of_points = 0;
    
    for (int t = 0; t < int(THREAD_COUNT); ++t) {
        number_of_points+= int(visiblePerThread_points[t].size());
        for (Point3D* p : visiblePerThread_points[t]) {
            if (p->a==1){
                p->render();
            }else{
                transparent_points_indexes.push_back(p->ID);
            }
        }
    }
    
    renderUI(); 
    record_profile_stage(4);
    
    after = std::chrono::high_resolution_clock::now();
    
    elapsed = std::chrono::duration<double>(after - before).count(); 
    
    //std::cout<<elapsed<<" ";
    
    //std::cout<<number_of_points<<"   ";
    //----render points
    
    
    
    // TRANSPARENCY BELOW

    const bool has_transparency =
        !transparent_tris_indexes.empty() ||
        !transparent_point_clusters_indexes.empty() ||
        !transparent_points_indexes.empty();

    if (has_transparency) {
        WINDOWBUFFER.initialise_transparency();

        for (int t_index : transparent_tris_indexes){
            Triangle3D& tri = triangles[t_index];
            tri.render();
        }

        for (int p_index : transparent_point_clusters_indexes){
            Point3D* point = temp_triangle_points[p_index];
            point->render();
        }

        for (int p_index : transparent_points_indexes){
            Point3D& point = points[p_index];
            point.render();
        }

        WINDOWBUFFER.render_transparency_buffer();
    }

    record_profile_stage(5);
#if ENABLE_RASTER_PROFILING
    report_render_profile(
        meshes.size() - temp_mesh_points.size(),
        visiblePerThread_triangle_indexes.size() == 0
            ? 0
            : [&]() {
                uint64_t count = 0;
                for (const auto& indexes : visiblePerThread_triangle_indexes) {
                    count += indexes.size();
                }
                return count;
            }(),
        number_of_point_clusters,
        number_of_lines,
        number_of_points
    );
#endif
    
    
    
    return 0; 

}


int handleInputs(){
    
    double moveSpeed = CAMERA3D.moveSpeed * DELTATIME * TARGETFPS;
    double rotateSpeed = CAMERA3D.rotateSpeed * DELTATIME * TARGETFPS;
    //std::cout<<DELTATIME;
    
    
    
    for (int i = 0; i < Button::BUTTONS_COUNT; i++)
    {
        std::string keyname = "blank";
        std::string pressed_keyname = "blank";
        
        if (WINDOWDATA.input.keyBoard[i].held){
            keyname = std::string(Button::buttonNames[i]);
            //std::cout << keyname << " ";
        }
        if (WINDOWDATA.input.keyBoard[i].pressed){
            pressed_keyname = std::string(Button::buttonNames[i]);
        }
        
        
    }
    //std::cout << "\n";
    
    return 0;
}


void getDelta(){
    auto now = std::chrono::high_resolution_clock::now();
    DELTATIME = std::chrono::duration<double>(now - LASTTIME).count();
    LASTTIME = now;
}

void countFrame(){
    FRAMECOUNT++; 
    auto now = std::chrono::high_resolution_clock::now(); 
    double elapsed = std::chrono::duration<double>(now - LASTTIME_FRAME).count(); 
    if (elapsed >= 1.0) { 
        FPS = FRAMECOUNT / elapsed; 
        FRAMECOUNT = 0; 
        LASTTIME_FRAME = now; 
        assert((FPS>0.2)==true); //crash or error failsafe
    } 
}




LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    LRESULT result = 0;
    
    switch (msg)
    {
        case WM_CREATE: //create FPS timer on creation
        {
            SetTimer(hwnd, 1, 1000/(TARGETFPS), nullptr); // ~100 fps (10 milliseconds per interval)
            return 0;
        }

        case WM_TIMER: //every frame do ...
        {
            getDelta();
            
            InvalidateRect(hwnd, nullptr, FALSE); //mark screen as available to draw
            
            handleInputs();
            
            processInputAfter(WINDOWDATA.input);
            
            return 0;
        }
        
        case WM_PAINT: //draw
        {

            PAINTSTRUCT Paint;
            HDC hdc = BeginPaint(hwnd, &Paint);
            
            StretchDIBits(
                hdc,
                0, 0, WIDTH, HEIGHT,
                0, 0, WIDTH, HEIGHT,
                WINDOWBUFFER.colour_buffer,
                &bitmapInfo,
                DIB_RGB_COLORS,
                SRCCOPY
            );
            
            
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(0, 0, 0));

            char fpsText[64];
            sprintf_s(fpsText, "FPS: %.1f", FPS);
            
            TextOutA(
                hdc,
                5,
                HEIGHT - 20,
                fpsText,
                (int)strlen(fpsText)
            );

            EndPaint(hwnd, &Paint);
            
            return 0;
        }
        
        case WM_LBUTTONDOWN:
            processEventButton(WINDOWDATA.input.lMouseButton, true);
        break;
        case WM_MOUSEMOVE:
            // lParam contains client-area coordinates. Keep these in the
            // same top-left-origin convention used by the diagnostic picker.
            WINDOWDATA.input.cursorX = static_cast<int>(static_cast<short>(LOWORD(lParam)));
            WINDOWDATA.input.cursorY = static_cast<int>(static_cast<short>(HIWORD(lParam)));
        break;
        case WM_LBUTTONUP:
            processEventButton(WINDOWDATA.input.lMouseButton, false);
        break;
        
        case WM_RBUTTONDOWN:
            processEventButton(WINDOWDATA.input.rMouseButton, true);
        break;
        case WM_RBUTTONUP:
            processEventButton(WINDOWDATA.input.rMouseButton, false);
        break;
        
        
        case WM_SYSKEYDOWN:
        case WM_KEYDOWN:
        {
            for (int i = 0; i < Button::BUTTONS_COUNT; i++)
            {
                if (wParam == (WPARAM)Button::buttonValues[i])
                {
                    processEventButton(WINDOWDATA.input.keyBoard[i], true);
                }
            }
        }
        break;

        case WM_SYSKEYUP:
        case WM_KEYUP:
        {
            bool altWasDown = lParam & (1 << 29);

            for (int i = 0; i < Button::BUTTONS_COUNT; i++)
            {
                if (wParam == (WPARAM)Button::buttonValues[i])
                {
                    processEventButton(WINDOWDATA.input.keyBoard[i], false);
                    WINDOWDATA.input.keyBoard[i].altWasDown = altWasDown;
                }
            }

            result = DefWindowProc(hwnd, msg, wParam, lParam);
        }
        break;
        
        case WM_SETFOCUS:
            WINDOWDATA.input.focused = true;
        break;

        case WM_KILLFOCUS:
            WINDOWDATA.input.focused = false;
        break;

        case WM_DESTROY:
            KillTimer(hwnd, 1); // stop timer
            PostQuitMessage(0);
            WINDOWDATA.running =  false;
            return 0;
        
        default:
            result = DefWindowProc(hwnd, msg, wParam, lParam);
        break;
    }

    return result;
}


bool initialise_graphics_window()
{
    HINSTANCE hInstance = GetModuleHandleA(nullptr);
    int nCmdShow = SW_SHOWDEFAULT;

    LASTTIME = std::chrono::high_resolution_clock::now();
    LASTTIME_FRAME = LASTTIME;
    
    //AllocConsole();
    //freopen("CONOUT$", "w", stdout);
    FRAMECOUNT = 60; //first second
    
    
    bitmapInfo.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bitmapInfo.bmiHeader.biWidth       = WIDTH;
    bitmapInfo.bmiHeader.biHeight      = -HEIGHT; // top-down
    bitmapInfo.bmiHeader.biPlanes      = 1;
    bitmapInfo.bmiHeader.biBitCount    = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;
    
    WINDOWBUFFER.setH(HEIGHT);
    WINDOWBUFFER.setW(WIDTH);
    WINDOWBUFFER.colour_buffer = (uint32_t*)VirtualAlloc(
        0,
        WIDTH * HEIGHT * sizeof(uint32_t),
        MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE
    );
    
    WINDOWBUFFER.z_buffer = (double*)VirtualAlloc(
        0,
        WIDTH * HEIGHT * sizeof(double),
        MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE
    );
    
    WINDOWBUFFER.transparency_buffer = (transparency_pixel*)VirtualAlloc(
        0,
        WIDTH * HEIGHT * sizeof(transparency_pixel),
        MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE
    );
    
    
    const char CLASS_NAME[] = "Desktop City Game";
    const char WINDOW_NAME[] = "Desktop City Game";

    WNDCLASSA wc = {};
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    auto regResult = RegisterClassA(&wc);
    if (!regResult) {
        DWORD err = GetLastError();
        char buf[256];
        sprintf(buf, "RegisterClass failed: %lu", err);
        MessageBoxA(NULL, buf, "Error", MB_OK);
        return false;
    }

    HWND hwnd = CreateWindowExA(
        0,
        CLASS_NAME,
        WINDOW_NAME,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WIDTH, HEIGHT,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );
    
    if (!hwnd) {
        DWORD err = GetLastError();
        char buf[256];
        sprintf(buf, "CreateWindowEx failed: %lu", err);
        MessageBoxA(NULL, buf, "Error", MB_OK);
        return false;
    }

    GRAPHICS_WINDOW = hwnd;
    ShowWindow(GRAPHICS_WINDOW, nCmdShow);
    UpdateWindow(GRAPHICS_WINDOW);
    return true;
}




//-----------------
// I/O
//-----------------


void poll_events()
{
    MSG msg;

    // Mouse edge events are consumed once per application poll. Keeping
    // them latched until here prevents a fast press/release from being
    // erased by the renderer timer before the game reads it.
    WINDOWDATA.input.lMouseButton.pressed = 0;
    WINDOWDATA.input.lMouseButton.released = 0;
    WINDOWDATA.input.rMouseButton.pressed = 0;
    WINDOWDATA.input.rMouseButton.released = 0;

    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT) {
            WINDOWDATA.running = false;
        }

        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}


namespace Graphics {

    void set_debug_ui_enabled(bool enabled)
    {
        DEBUG_UI_ENABLED = enabled;
    }

    namespace {
        Input public_input;

        std::unordered_map<TextureId, Texture> textures;
        std::unordered_map<std::string, TextureId> texture_paths;
        TextureId next_texture_id = 1;

        struct CachedMesh {
            uint64_t revision = UINT64_MAX;
            std::vector<::Triangle3D> triangles;
            ::Vec3 local_centre;
            double local_radius = 0.0;
        };

        std::unordered_map<const Mesh*, CachedMesh> mesh_cache;
        std::unordered_map<const Mesh*, MeshId> mesh_ids;
        MeshId next_mesh_id = 0;
    }

    TextureId create_texture(Texture texture)
    {
        if (texture.width <= 0 || texture.height <= 0 ||
            texture.rgba8.size() != static_cast<size_t>(texture.width) *
                                      static_cast<size_t>(texture.height)) {
            return InvalidTexture;
        }

        const TextureId id = next_texture_id++;
        textures.emplace(id, std::move(texture));
        return id;
    }

    TextureId load_texture(const char* path)
    {
        if (path == nullptr) {
            return InvalidTexture;
        }
        const std::string cache_key(path);
        const auto cached = texture_paths.find(cache_key);
        if (cached != texture_paths.end()) {
            return cached->second;
        }

        const int path_length = MultiByteToWideChar(
            CP_UTF8, 0, path, -1, nullptr, 0);
        if (path_length <= 1) {
            return InvalidTexture;
        }
        std::wstring wide_path(static_cast<size_t>(path_length), L'\0');
        MultiByteToWideChar(
            CP_UTF8, 0, path, -1, wide_path.data(), path_length);
        wide_path.resize(static_cast<size_t>(path_length - 1));

        IWICImagingFactory* factory = nullptr;
        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        IWICFormatConverter* converter = nullptr;
        Texture texture;
        HRESULT hr = CoCreateInstance(
            CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
            IID_IWICImagingFactory, reinterpret_cast<void**>(&factory));
        if (FAILED(hr)) {
            return InvalidTexture;
        }

        hr = factory->CreateDecoderFromFilename(
            wide_path.c_str(), nullptr, GENERIC_READ,
            WICDecodeMetadataCacheOnLoad, &decoder);
        if (SUCCEEDED(hr)) {
            hr = decoder->GetFrame(0, &frame);
        }
        if (SUCCEEDED(hr)) {
            hr = factory->CreateFormatConverter(&converter);
        }
        if (SUCCEEDED(hr)) {
            hr = converter->Initialize(
                frame, GUID_WICPixelFormat32bppRGBA,
                WICBitmapDitherTypeNone, nullptr, 0.0,
                WICBitmapPaletteTypeCustom);
        }

        UINT width = 0;
        UINT height = 0;
        if (SUCCEEDED(hr)) {
            hr = frame->GetSize(&width, &height);
        }
        if (SUCCEEDED(hr) && width > 0 && height > 0) {
            texture.width = static_cast<int>(width);
            texture.height = static_cast<int>(height);
            std::vector<uint8_t> rgba(
                static_cast<size_t>(width) * height * 4);
            hr = converter->CopyPixels(
                nullptr, width * 4, static_cast<UINT>(rgba.size()), rgba.data());
            if (SUCCEEDED(hr)) {
                texture.rgba8.resize(static_cast<size_t>(width) * height);
                for (size_t i = 0; i < texture.rgba8.size(); ++i) {
                    const uint8_t* pixel = rgba.data() + i * 4;
                    texture.rgba8[i] =
                        (static_cast<uint32_t>(pixel[0]) << 24) |
                        (static_cast<uint32_t>(pixel[1]) << 16) |
                        (static_cast<uint32_t>(pixel[2]) << 8) |
                        static_cast<uint32_t>(pixel[3]);
                }
            }
        }

        if (converter != nullptr) converter->Release();
        if (frame != nullptr) frame->Release();
        if (decoder != nullptr) decoder->Release();
        factory->Release();
        if (FAILED(hr)) {
            return InvalidTexture;
        }
        const TextureId id = create_texture(std::move(texture));
        if (id != InvalidTexture) {
            texture_paths.emplace(cache_key, id);
        }
        return id;
    }

    bool destroy_texture(TextureId texture)
    {
        if (texture == InvalidTexture) {
            return false;
        }
        for (auto it = texture_paths.begin(); it != texture_paths.end(); ++it) {
            if (it->second == texture) {
                texture_paths.erase(it);
                break;
            }
        }
        return textures.erase(texture) != 0;
    }

    bool sample_texture(TextureId texture, double u, double v,
                        TextureAddressMode address_u,
                        TextureAddressMode address_v,
                        uint32_t& rgb, double& alpha)
    {
        const auto it = textures.find(texture);
        if (it == textures.end()) {
            return false;
        }

        const Texture& image = it->second;
        const auto address = [](double coordinate, TextureAddressMode mode) {
            if (mode == TextureAddressMode::Repeat) {
                coordinate -= std::floor(coordinate);
                return coordinate < 0.0 ? coordinate + 1.0 : coordinate;
            }
            return std::clamp(coordinate, 0.0, 1.0);
        };
        u = address(u, address_u);
        v = address(v, address_v);
        const int x = std::min(image.width - 1,
            static_cast<int>(u * image.width));
        const int y = std::min(image.height - 1,
            static_cast<int>(v * image.height));
        const uint32_t pixel = image.rgba8[static_cast<size_t>(y) * image.width + x];
        const uint32_t r = (pixel >> 24) & 0xff;
        const uint32_t g = (pixel >> 16) & 0xff;
        const uint32_t b = (pixel >> 8) & 0xff;
        alpha = static_cast<double>(pixel & 0xff) / 255.0;
        rgb = (r << 16) | (g << 8) | b;
        return true;
    }

#if 0 // Experimental texture impostors are intentionally disabled for now.
    bool initialise_impostors(const Mesh& mesh, int view_count, int resolution)
    {
        if (mesh.vertices.empty() || mesh.triangles.empty() ||
            view_count <= 0 || resolution < 8) {
            return false;
        }
        view_count = std::clamp(view_count, 1, 32);
        resolution = std::clamp(resolution, 8, 512);

        ImpostorSet& set = impostor_cache[&mesh];
        if (set.revision == mesh.revision &&
            static_cast<int>(set.views.size()) == view_count) {
            return true;
        }
        for (TextureId id : set.views) {
            textures.erase(id);
        }
        set.views.clear();

        Vec3 centre{};
        for (const Vec3& vertex : mesh.vertices) {
            centre.x += vertex.x;
            centre.y += vertex.y;
            centre.z += vertex.z;
        }
        const double vertex_count = static_cast<double>(mesh.vertices.size());
        centre.x /= vertex_count;
        centre.y /= vertex_count;
        centre.z /= vertex_count;

        double radius = 0.0;
        for (const Vec3& vertex : mesh.vertices) {
            radius = std::max(radius, std::sqrt(
                (vertex.x - centre.x) * (vertex.x - centre.x) +
                (vertex.y - centre.y) * (vertex.y - centre.y) +
                (vertex.z - centre.z) * (vertex.z - centre.z)));
        }
        if (radius <= 0.0) {
            return false;
        }

        const double scale = (resolution - 2.0) / (2.0 * radius);
        const bool has_uvs = mesh.uvs.size() == mesh.vertices.size();
        const double pi = 3.14159265358979323846;

        for (int view = 0; view < view_count; ++view) {
            Texture texture;
            texture.width = resolution;
            texture.height = resolution;
            texture.revision = mesh.revision;
            texture.rgba8.assign(static_cast<size_t>(resolution) * resolution, 0u);
            std::vector<double> depth(texture.rgba8.size(), -1.0e30);
            const double angle = (2.0 * pi * view) / view_count;
            const Vec3 camera_direction{
                std::sin(angle), 0.0, std::cos(angle)};
            const Vec3 right{
                std::cos(angle), 0.0, -std::sin(angle)};

            for (const std::array<int, 3>& indices : mesh.triangles) {
                if (indices[0] < 0 || indices[1] < 0 || indices[2] < 0 ||
                    indices[0] >= static_cast<int>(mesh.vertices.size()) ||
                    indices[1] >= static_cast<int>(mesh.vertices.size()) ||
                    indices[2] >= static_cast<int>(mesh.vertices.size())) {
                    continue;
                }

                const Vec3 points[] = {
                    mesh.vertices[indices[0]],
                    mesh.vertices[indices[1]],
                    mesh.vertices[indices[2]]};
                double sx[3];
                double sy[3];
                double sz[3];
                for (int i = 0; i < 3; ++i) {
                    const Vec3 relative{
                        points[i].x - centre.x,
                        points[i].y - centre.y,
                        points[i].z - centre.z};
                    sx[i] = resolution * 0.5 +
                            (relative.x * right.x + relative.z * right.z) * scale;
                    sy[i] = resolution * 0.5 - relative.y * scale;
                    sz[i] = relative.x * camera_direction.x +
                            relative.z * camera_direction.z;
                }

                const double denominator =
                    (sy[1] - sy[2]) * (sx[0] - sx[2]) +
                    (sx[2] - sx[1]) * (sy[0] - sy[2]);
                if (std::abs(denominator) < 1.0e-9) {
                    continue;
                }

                const int min_x = std::max(0, static_cast<int>(std::floor(
                    std::min({sx[0], sx[1], sx[2]}))));
                const int max_x = std::min(resolution - 1, static_cast<int>(std::ceil(
                    std::max({sx[0], sx[1], sx[2]}))));
                const int min_y = std::max(0, static_cast<int>(std::floor(
                    std::min({sy[0], sy[1], sy[2]}))));
                const int max_y = std::min(resolution - 1, static_cast<int>(std::ceil(
                    std::max({sy[0], sy[1], sy[2]}))));

                for (int y = min_y; y <= max_y; ++y) {
                    for (int x = min_x; x <= max_x; ++x) {
                        const double px = x + 0.5;
                        const double py = y + 0.5;
                        const double w0 = ((sy[1] - sy[2]) * (px - sx[2]) +
                                           (sx[2] - sx[1]) * (py - sy[2])) / denominator;
                        const double w1 = ((sy[2] - sy[0]) * (px - sx[2]) +
                                           (sx[0] - sx[2]) * (py - sy[2])) / denominator;
                        const double w2 = 1.0 - w0 - w1;
                        if (w0 < 0.0 || w1 < 0.0 || w2 < 0.0) {
                            continue;
                        }

                        const size_t pixel_index = static_cast<size_t>(y * resolution + x);
                        const double pixel_depth = w0 * sz[0] + w1 * sz[1] + w2 * sz[2];
                        if (pixel_depth <= depth[pixel_index]) {
                            continue;
                        }

                        uint32_t rgb =
                            (static_cast<uint32_t>(std::clamp(mesh.colour.r, 0, 255)) << 24) |
                            (static_cast<uint32_t>(std::clamp(mesh.colour.g, 0, 255)) << 16) |
                            (static_cast<uint32_t>(std::clamp(mesh.colour.b, 0, 255)) << 8) |
                            static_cast<uint32_t>(std::clamp(
                                static_cast<int>(mesh.colour.a * 255.0), 0, 255));
                        double alpha = mesh.colour.a;
                        if (has_uvs && mesh.material.texture != InvalidTexture) {
                            const Vec2& uv0 = mesh.uvs[indices[0]];
                            const Vec2& uv1 = mesh.uvs[indices[1]];
                            const Vec2& uv2 = mesh.uvs[indices[2]];
                            const double u = w0 * uv0.x + w1 * uv1.x + w2 * uv2.x;
                            const double v = w0 * uv0.y + w1 * uv1.y + w2 * uv2.y;
                            sample_texture(mesh.material.texture,
                                           u, v,
                                           mesh.material.address_u,
                                           mesh.material.address_v,
                                           rgb, alpha);
                            rgb = (rgb & 0xffffff00u) |
                                  static_cast<uint32_t>(std::clamp(
                                      static_cast<int>(alpha * 255.0), 0, 255));
                        }
                        depth[pixel_index] = pixel_depth;
                        texture.rgba8[pixel_index] = rgb;
                    }
                }
            }
            set.views.push_back(create_texture(std::move(texture)));
        }
        set.revision = mesh.revision;
        return !set.views.empty();
    }

    const std::vector<TextureId>& impostor_views_for(const Mesh& mesh)
    {
        static const std::vector<TextureId> empty;
        const auto it = impostor_cache.find(&mesh);
        return it == impostor_cache.end() ? empty : it->second.views;
    }
#endif

    void RenderList::clear()
    {
        items.clear();
        ++revision;
    }

    InstanceId RenderList::submit(const Mesh& mesh, const Transform& transform)
    {
        items.push_back({&mesh, transform, 0});
        ++revision;
        return static_cast<InstanceId>(items.size() - 1);
    }

    bool RenderList::set_mesh(InstanceId instance, const Mesh& mesh)
    {
        if (instance >= items.size()) {
            return false;
        }
        if (items[instance].mesh != &mesh) {
            items[instance].mesh = &mesh;
            ++items[instance].revision;
        }
        return true;
    }

    bool RenderList::set_position(InstanceId instance, Vec3 position)
    {
        if (instance >= items.size()) {
            return false;
        }
        items[instance].transform.position = position;
        ++items[instance].revision;
        return true;
    }

    bool RenderList::set_rotation(InstanceId instance, Vec3 rotation)
    {
        if (instance >= items.size()) {
            return false;
        }
        items[instance].transform.rotation = rotation;
        ++items[instance].revision;
        return true;
    }

    bool RenderList::set_scale(InstanceId instance, Vec3 scale)
    {
        if (instance >= items.size()) {
            return false;
        }
        items[instance].transform.scale = scale;
        ++items[instance].revision;
        return true;
    }

    bool RenderList::set_transform(InstanceId instance, const Transform& transform)
    {
        if (instance >= items.size()) {
            return false;
        }
        items[instance].transform = transform;
        ++items[instance].revision;
        return true;
    }

    MeshId mesh_id(const Mesh& mesh)
    {
        auto [it, inserted] = mesh_ids.emplace(&mesh, next_mesh_id);
        if (inserted) {
            ++next_mesh_id;
        }
        return it->second;
    }

    void mark_mesh_changed(Mesh& mesh)
    {
        ++mesh.revision;
    }

    bool Input::key_down(Key key) const
    {
        const ::Input* input = static_cast<const ::Input*>(implementation_state);
        if (input == nullptr) {
            return false;
        }

        int button = -1;
        switch (key) {
            case Key::W:      button = ::Button::W; break;
            case Key::A:      button = ::Button::A; break;
            case Key::S:      button = ::Button::S; break;
            case Key::D:      button = ::Button::D; break;
            case Key::Z:      button = ::Button::Z; break;
            case Key::X:      button = ::Button::X; break;
            case Key::U:      button = ::Button::U; break;
            case Key::H:      button = ::Button::H; break;
            case Key::J:      button = ::Button::J; break;
            case Key::K:      button = ::Button::K; break;
            case Key::Y:      button = ::Button::Y; break;
            case Key::I:      button = ::Button::I; break;
            case Key::P:      button = ::Button::P; break;
            case Key::Escape: button = ::Button::Escape; break;
        }

        return button >= 0 && input->keyBoard[button].held != 0;
    }

    void move_camera(Vec3 local_direction, double distance)
    {
        CAMERA3D.move(
            {local_direction.x, local_direction.y, local_direction.z},
            distance);
    }

    void rotate_camera(Vec3 rotation_radians)
    {
        if (rotation_radians.x != 0.0) {
            CAMERA3D.pitch(rotation_radians.x);
        }
        if (rotation_radians.y != 0.0) {
            CAMERA3D.yaw(rotation_radians.y);
        }
        if (rotation_radians.z != 0.0) {
            CAMERA3D.roll(rotation_radians.z);
        }
    }

    void reset_camera()
    {
        CAMERA3D.position = {0.0, 0.0, 0.0};
        CAMERA3D.orientation = Quaternion::identity();
        CAMERA3D.debug_rotation = {0.0, 0.0, 0.0};
        ++camera_projection_revision;
    }

    void cursor_position(int& x, int& y)
    {
        x = WINDOWDATA.input.cursorX;
        y = WINDOWDATA.input.cursorY;
    }

    bool mouse_button_pressed(MouseButton button)
    {
        const ::Button& mouse = button == MouseButton::Left
            ? WINDOWDATA.input.lMouseButton
            : WINDOWDATA.input.rMouseButton;
        return mouse.pressed != 0;
    }

    bool mouse_button_held(MouseButton button)
    {
        const ::Button& mouse = button == MouseButton::Left
            ? WINDOWDATA.input.lMouseButton
            : WINDOWDATA.input.rMouseButton;
        return mouse.held != 0;
    }

    bool mouse_button_released(MouseButton button)
    {
        const ::Button& mouse = button == MouseButton::Left
            ? WINDOWDATA.input.lMouseButton
            : WINDOWDATA.input.rMouseButton;
        return mouse.released != 0;
    }

    void screen_size(int& width, int& height)
    {
        width = WIDTH;
        height = HEIGHT;
    }

    void draw_ui_rect(int x, int y, int width, int height, Colour colour)
    {
        render_2d_RECT(x, y, width, height,
                       std::tuple<int, int, int>(colour.r, colour.g, colour.b));
    }

    void draw_ui_text(int x, int y, const char* text, Colour colour, int scale)
    {
        if (text == nullptr || scale <= 0) {
            return;
        }

        // Small built-in 5x7 font for prototype UI labels. This keeps title
        // screen text in the framebuffer and avoids coupling game UI to GDI.
        static const char* glyphs[42][7] = {
            {"01110", "10001", "10001", "11111", "10001", "10001", "10001"}, // A
            {"11110", "10001", "10001", "11110", "10001", "10001", "11110"}, // B
            {"01111", "10000", "10000", "10000", "10000", "10000", "01111"}, // C
            {"11110", "10001", "10001", "10001", "10001", "10001", "11110"}, // D
            {"11111", "10000", "10000", "11110", "10000", "10000", "11111"}, // E
            {"11111", "10000", "10000", "11110", "10000", "10000", "10000"}, // F
            {"01111", "10000", "10000", "10111", "10001", "10001", "01111"}, // G
            {"10001", "10001", "10001", "11111", "10001", "10001", "10001"}, // H
            {"11111", "00100", "00100", "00100", "00100", "00100", "11111"}, // I
            {"00111", "00010", "00010", "00010", "10010", "10010", "01100"}, // J
            {"10001", "10010", "10100", "11000", "10100", "10010", "10001"}, // K
            {"10000", "10000", "10000", "10000", "10000", "10000", "11111"}, // L
            {"10001", "11011", "10101", "10101", "10001", "10001", "10001"}, // M
            {"10001", "11001", "10101", "10011", "10001", "10001", "10001"}, // N
            {"01110", "10001", "10001", "10001", "10001", "10001", "01110"}, // O
            {"11110", "10001", "10001", "11110", "10000", "10000", "10000"}, // P
            {"01110", "10001", "10001", "10001", "10101", "10010", "01101"}, // Q
            {"11110", "10001", "10001", "11110", "10100", "10010", "10001"}, // R
            {"01111", "10000", "10000", "01110", "00001", "00001", "11110"}, // S
            {"11111", "00100", "00100", "00100", "00100", "00100", "00100"}, // T
            {"10001", "10001", "10001", "10001", "10001", "10001", "01110"}, // U
            {"10001", "10001", "10001", "10001", "10001", "01010", "00100"}, // V
            {"10001", "10001", "10001", "10101", "10101", "10101", "01010"}, // W
            {"10001", "10001", "01010", "00100", "01010", "10001", "10001"}, // X
            {"10001", "10001", "01010", "00100", "00100", "00100", "00100"}, // Y
            {"11111", "00001", "00010", "00100", "01000", "10000", "11111"}, // Z
            {"00000", "00000", "00000", "00000", "00000", "00000", "00000"}, // space
            {"01110", "10001", "10011", "10101", "11001", "10001", "01110"}, // 0
            {"00100", "01100", "00100", "00100", "00100", "00100", "01110"}, // 1
            {"01110", "10001", "00001", "00010", "00100", "01000", "11111"}, // 2
            {"11110", "00001", "00001", "01110", "00001", "00001", "11110"}, // 3
            {"00010", "00110", "01010", "10010", "11111", "00010", "00010"}, // 4
            {"11111", "10000", "10000", "11110", "00001", "00001", "11110"}, // 5
            {"00110", "01000", "10000", "11110", "10001", "10001", "01110"}, // 6
            {"11111", "00001", "00010", "00100", "01000", "01000", "01000"}, // 7
            {"01110", "10001", "10001", "01110", "10001", "10001", "01110"}, // 8
            {"01110", "10001", "10001", "01111", "00001", "00010", "11100"}, // 9
            {"00000", "00000", "11111", "00000", "11111", "00000", "00000"}, // =
            {"00000", "00100", "01000", "10000", "01000", "00100", "00000"}, // (
            {"00000", "00100", "00010", "00001", "00010", "00100", "00000"}, // )
            {"00000", "00000", "00000", "00000", "00000", "00100", "00100"}, // ,
            {"00000", "00000", "00000", "01110", "00000", "00000", "00000"}  // -
        };

        for (int character_index = 0; text[character_index] != '\0'; ++character_index) {
            char character = text[character_index];
            if (character >= 'a' && character <= 'z') {
                character = static_cast<char>(character - 'a' + 'A');
            }
            int glyph_index = -1;
            if (character >= 'A' && character <= 'Z') {
                glyph_index = character - 'A';
            } else if (character == ' ') {
                glyph_index = 26;
            } else if (character >= '0' && character <= '9') {
                glyph_index = 27 + character - '0';
            } else if (character == '=') {
                glyph_index = 37;
            } else if (character == '(') {
                glyph_index = 38;
            } else if (character == ')') {
                glyph_index = 39;
            } else if (character == ',') {
                glyph_index = 40;
            } else if (character == '-') {
                glyph_index = 41;
            }
            if (glyph_index < 0 || glyph_index >= 42) {
                continue;
            }
            for (int row = 0; row < 7; ++row) {
                for (int column = 0; column < 5; ++column) {
                    if (glyphs[glyph_index][row][column] == '1') {
                        render_2d_RECT(x + character_index * 6 * scale + column * scale,
                                       y + (6 - row) * scale, scale, scale,
                                       std::tuple<int, int, int>(colour.r, colour.g, colour.b));
                    }
                }
            }
        }
    }

    Vec3 camera_position()
    {
        return {CAMERA3D.position.x, CAMERA3D.position.y, CAMERA3D.position.z};
    }

    Vec3 camera_rotation()
    {
        return {CAMERA3D.debug_rotation.x,
                CAMERA3D.debug_rotation.y,
                CAMERA3D.debug_rotation.z};
    }

    Vec3 camera_ray_direction(double screen_x, double screen_y)
    {
        const double ndc_x = (screen_x / WIDTH) * 2.0 - 1.0;
        const double ndc_y = 1.0 - (screen_y / HEIGHT) * 2.0;
        const ::Vec3 local_direction{
            ndc_x / CAMERA3D.f,
            ndc_y / CAMERA3D.f,
            1.0};
        const ::Vec3 world_direction =
            normalize(rotateVec(CAMERA3D.orientation, local_direction));
        return {world_direction.x, world_direction.y, world_direction.z};
    }

    const Input& get_input()
    {
        public_input.implementation_state = &WINDOWDATA.input;
        return public_input;
    }

    bool init()
    {
        const HRESULT com_result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(com_result) && com_result != RPC_E_CHANGED_MODE) {
            return false;
        }
        return initialise_graphics_window();
    }

    void poll_events()
    {
        ::poll_events();
    }

    bool should_close()
    {
        return !WINDOWDATA.running;
    }

    double delta_time()
    {
        return DELTATIME;
    }

    void begin_frame()
    {
        WINDOWBUFFER.clear();
    }

    void render(const RenderList& render_list)
    {
        const auto render_list_start = std::chrono::steady_clock::now();
        static const RenderList* cached_render_list = nullptr;
        static uint64_t cached_render_list_revision = UINT64_MAX;
        static std::vector<uint64_t> cached_mesh_revisions;
        static std::vector<uint64_t> cached_item_revisions;
        static std::vector<int> cached_mesh_indices;
        static std::vector<size_t> dirty_items;

        bool rebuild_scene = cached_render_list != &render_list ||
                             cached_render_list_revision != render_list.revision ||
                             cached_mesh_revisions.size() != render_list.items.size() ||
                             cached_item_revisions.size() != render_list.items.size();

        if (!rebuild_scene) {
            dirty_items.clear();
            for (size_t i = 0; i < render_list.items.size(); ++i) {
                const RenderItem& item = render_list.items[i];
                const uint64_t mesh_revision = item.mesh != nullptr
                    ? item.mesh->revision
                    : UINT64_MAX;
                if (cached_mesh_revisions[i] != mesh_revision) {
                    rebuild_scene = true;
                    break;
                }
                if (cached_item_revisions[i] != item.revision) {
                    dirty_items.push_back(i);
                }
            }
        }

        if (rebuild_scene) {
            ++SETUP_PROFILE.render_list_full_rebuilds;
            ::triangles.clear();
            ::meshes.clear();
            ::mesh_scene_dirty_ids.clear();
            cached_mesh_revisions.clear();
            cached_item_revisions.clear();
            cached_mesh_indices.clear();
            cached_mesh_revisions.reserve(render_list.items.size());
            cached_item_revisions.reserve(render_list.items.size());
            cached_mesh_indices.reserve(render_list.items.size());

            size_t triangle_capacity = 0;
            for (const RenderItem& item : render_list.items) {
                if (item.mesh != nullptr) {
                    triangle_capacity += item.mesh->triangles.size();
                }
            }
            ::triangles.reserve(triangle_capacity);
            ::meshes.reserve(render_list.items.size());

            for (const RenderItem& item : render_list.items) {
                if (item.mesh == nullptr) {
                    cached_mesh_revisions.push_back(UINT64_MAX);
                    cached_item_revisions.push_back(item.revision);
                    cached_mesh_indices.push_back(-1);
                    continue;
                }

                const Mesh& mesh = *item.mesh;
                cached_mesh_revisions.push_back(mesh.revision);
                cached_item_revisions.push_back(item.revision);
                CachedMesh& cached = mesh_cache[&mesh];

            if (cached.revision != mesh.revision) {
                cached.triangles.clear();

                for (size_t triangle_index = 0;
                     triangle_index < mesh.triangles.size(); ++triangle_index) {
                    const std::array<int, 3>& indices = mesh.triangles[triangle_index];
                    if (indices[0] < 0 || indices[1] < 0 || indices[2] < 0 ||
                        indices[0] >= static_cast<int>(mesh.vertices.size()) ||
                        indices[1] >= static_cast<int>(mesh.vertices.size()) ||
                        indices[2] >= static_cast<int>(mesh.vertices.size())) {
                        continue;
                    }

                    auto vertex = [&](int index) {
                        const Vec3& value = mesh.vertices[index];
                        return std::tuple<double, double, double>(value.x, value.y, value.z);
                    };

                    const Colour& colour = mesh.triangle_colours.size() == mesh.triangles.size()
                        ? mesh.triangle_colours[triangle_index] : mesh.colour;
                    cached.triangles.push_back(::create_basic_tri(
                        vertex(indices[0]), vertex(indices[1]), vertex(indices[2]),
                        std::tuple<int, int, int, double>(
                            colour.r, colour.g, colour.b, colour.a)
                    ));

                    ::Triangle3D& triangle = cached.triangles.back();
                    triangle.texture_id = mesh.material.texture;
                    triangle.address_u = mesh.material.address_u;
                    triangle.address_v = mesh.material.address_v;
                    triangle.textured = triangle.texture_id != Graphics::InvalidTexture &&
                                        mesh.uvs.size() == mesh.vertices.size();

                    if (mesh.uvs.size() == mesh.vertices.size()) {
                        const Graphics::Vec2& uv0 = mesh.uvs[indices[0]];
                        const Graphics::Vec2& uv1 = mesh.uvs[indices[1]];
                        const Graphics::Vec2& uv2 = mesh.uvs[indices[2]];
                        triangle.point1.u = uv0.x;
                        triangle.point1.v = uv0.y;
                        triangle.point2.u = uv1.x;
                        triangle.point2.v = uv1.y;
                        triangle.point3.u = uv2.x;
                        triangle.point3.v = uv2.y;
                    }
                }

                if (!cached.triangles.empty()) {
                    ::Vec3 centre{};
                    const size_t vertex_count = cached.triangles.size() * 3;
                    for (const ::Triangle3D& triangle : cached.triangles) {
                        centre.x += triangle.point1.x + triangle.point2.x + triangle.point3.x;
                        centre.y += triangle.point1.y + triangle.point2.y + triangle.point3.y;
                        centre.z += triangle.point1.z + triangle.point2.z + triangle.point3.z;
                    }
                    centre.x /= static_cast<double>(vertex_count);
                    centre.y /= static_cast<double>(vertex_count);
                    centre.z /= static_cast<double>(vertex_count);
                    cached.local_centre = centre;
                    cached.local_radius = 0.0;
                    for (const ::Triangle3D& triangle : cached.triangles) {
                        const ::Vec3 points[] = {
                            {triangle.point1.x, triangle.point1.y, triangle.point1.z},
                            {triangle.point2.x, triangle.point2.y, triangle.point2.z},
                            {triangle.point3.x, triangle.point3.y, triangle.point3.z}};
                        for (const ::Vec3& point : points) {
                            cached.local_radius = std::max(
                                cached.local_radius,
                                Vec3distance_circle(cached.local_centre, point));
                        }
                    }
                }

                cached.revision = mesh.revision;
            }

                const int first_triangle = static_cast<int>(::triangles.size());
                ::triangles.insert(::triangles.end(), cached.triangles.begin(), cached.triangles.end());

                Quaternion rotation = Quaternion::identity();
                rotation = fromAxisAngle({1, 0, 0}, item.transform.rotation.x) * rotation;
                rotation = fromAxisAngle({0, 1, 0}, item.transform.rotation.y) * rotation;
                rotation = fromAxisAngle({0, 0, 1}, item.transform.rotation.z) * rotation;
                rotation = rotation.normalized();

                for (int triangle_index = first_triangle;
                     triangle_index < static_cast<int>(::triangles.size());
                     ++triangle_index) {
                    Triangle3D& triangle = ::triangles[triangle_index];
                    Point3D* triangle_points[] = {
                        &triangle.point1, &triangle.point2, &triangle.point3
                    };

                    for (Point3D* point : triangle_points) {
                        ::Vec3 local_point{
                            point->x * item.transform.scale.x,
                            point->y * item.transform.scale.y,
                            point->z * item.transform.scale.z
                        };
                        ::Vec3 rotated_point = rotateVec(rotation, local_point);

                        point->x = rotated_point.x + item.transform.position.x;
                        point->y = rotated_point.y + item.transform.position.y;
                        point->z = rotated_point.z + item.transform.position.z;
                    }
                }

                const int triangle_count = static_cast<int>(::triangles.size()) - first_triangle;
                if (triangle_count > 0) {
                    cached_mesh_indices.push_back(static_cast<int>(::meshes.size()));
                    ::create_mesh("render_list_mesh", triangle_count);
                } else {
                    cached_mesh_indices.push_back(-1);
                }
            }

            cached_render_list = &render_list;
            cached_render_list_revision = render_list.revision;
            ++::mesh_scene_generation;
        } else if (!dirty_items.empty()) {
            SETUP_PROFILE.render_list_dirty_items += dirty_items.size();
            auto apply_transform = [](Triangle3D& triangle,
                                      const Transform& transform,
                                      const Quaternion& rotation) {
                Point3D* points[] = {&triangle.point1, &triangle.point2, &triangle.point3};
                for (Point3D* point : points) {
                    const ::Vec3 local{
                        point->x * transform.scale.x,
                        point->y * transform.scale.y,
                        point->z * transform.scale.z};
                    const ::Vec3 rotated = rotateVec(rotation, local);
                    point->x = rotated.x + transform.position.x;
                    point->y = rotated.y + transform.position.y;
                    point->z = rotated.z + transform.position.z;
                }
            };

            for (size_t item_index : dirty_items) {
                const RenderItem& item = render_list.items[item_index];
                const int mesh_index = cached_mesh_indices[item_index];
                if (item.mesh == nullptr || mesh_index < 0) {
                    continue;
                }

                const CachedMesh& cached = mesh_cache[item.mesh];
                Mesh3D& mesh = ::meshes[mesh_index];
                Quaternion rotation = Quaternion::identity();
                rotation = fromAxisAngle({1, 0, 0}, item.transform.rotation.x) * rotation;
                rotation = fromAxisAngle({0, 1, 0}, item.transform.rotation.y) * rotation;
                rotation = fromAxisAngle({0, 0, 1}, item.transform.rotation.z) * rotation;
                rotation = rotation.normalized();
                for (size_t local_index = 0; local_index < cached.triangles.size(); ++local_index) {
                    Triangle3D& triangle = ::triangles[mesh.start_index + static_cast<int>(local_index)];
                    triangle = cached.triangles[local_index];
                    apply_transform(triangle, item.transform, rotation);
                }

                const ::Vec3 scaled_centre{
                    cached.local_centre.x * item.transform.scale.x,
                    cached.local_centre.y * item.transform.scale.y,
                    cached.local_centre.z * item.transform.scale.z};
                mesh.centre_position = rotateVec(rotation, scaled_centre);
                mesh.centre_position.x += item.transform.position.x;
                mesh.centre_position.y += item.transform.position.y;
                mesh.centre_position.z += item.transform.position.z;
                const double max_scale = std::max({
                    std::abs(item.transform.scale.x),
                    std::abs(item.transform.scale.y),
                    std::abs(item.transform.scale.z)});
                mesh.furthest_point_radius = cached.local_radius * max_scale;
                ++mesh.world_revision;
                ::mesh_scene_dirty_ids.push_back(mesh_index);
                cached_item_revisions[item_index] = item.revision;
            }
            ++::mesh_scene_generation;
        }

        SETUP_PROFILE.render_list_ms += std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - render_list_start).count();
        ::renderScene();
    }

    uint64_t framebuffer_hash()
    {
        // FNV-1a over the rendered colour buffer. This is intentionally a
        // read-only diagnostic API for the fixed-scene benchmark; depth and
        // transparency scratch buffers are not part of the visible image.
        constexpr uint64_t offset_basis = 14695981039346656037ull;
        constexpr uint64_t prime = 1099511628211ull;
        uint64_t hash = offset_basis;
        const size_t pixel_count = static_cast<size_t>(WIDTH) * HEIGHT;
        for (size_t i = 0; i < pixel_count; ++i) {
            uint32_t pixel = WINDOWBUFFER.colour_buffer[i];
            for (int byte = 0; byte < 4; ++byte) {
                hash ^= static_cast<uint8_t>(pixel & 0xffu);
                hash *= prime;
                pixel >>= 8;
            }
        }
        return hash;
    }

    uint64_t framebuffer_count_not_colour(uint32_t packed_rgb)
    {
        uint64_t count = 0;
        const size_t pixel_count = static_cast<size_t>(WIDTH) * HEIGHT;
        for (size_t i = 0; i < pixel_count; ++i) {
            if ((WINDOWBUFFER.colour_buffer[i] & 0x00ffffffu) !=
                (packed_rgb & 0x00ffffffu)) {
                ++count;
            }
        }
        return count;
    }

    bool framebuffer_save_bmp(const char* path)
    {
        if (path == nullptr) {
            return false;
        }

        std::ofstream output(path, std::ios::binary);
        if (!output) {
            return false;
        }

        constexpr uint32_t width = WIDTH;
        constexpr uint32_t height = HEIGHT;
        constexpr uint32_t row_bytes = width * 3;
        constexpr uint32_t pixel_bytes = row_bytes * height;
        constexpr uint32_t file_bytes = 54 + pixel_bytes;

        auto write_u16 = [&](uint16_t value) {
            output.put(static_cast<char>(value & 0xffu));
            output.put(static_cast<char>((value >> 8) & 0xffu));
        };
        auto write_u32 = [&](uint32_t value) {
            for (int shift = 0; shift < 32; shift += 8) {
                output.put(static_cast<char>((value >> shift) & 0xffu));
            }
        };

        write_u16(0x4d42);
        write_u32(file_bytes);
        write_u16(0);
        write_u16(0);
        write_u32(54);
        write_u32(40);
        write_u32(width);
        write_u32(height);
        write_u16(1);
        write_u16(24);
        write_u32(0);
        write_u32(pixel_bytes);
        write_u32(0);
        write_u32(0);
        write_u32(0);
        write_u32(0);

        // The renderer stores rows bottom-up, matching a positive BMP height.
        for (uint32_t y = 0; y < height; ++y) {
            for (uint32_t x = 0; x < width; ++x) {
                const uint32_t pixel = WINDOWBUFFER.colour_buffer[y * width + x];
                output.put(static_cast<char>(pixel & 0xffu));
                output.put(static_cast<char>((pixel >> 8) & 0xffu));
                output.put(static_cast<char>((pixel >> 16) & 0xffu));
            }
        }
        return static_cast<bool>(output);
    }

    void present()
    {
        if (GRAPHICS_WINDOW != nullptr) {
            // Count completed render/present cycles, not WM_TIMER messages.
            countFrame();
            InvalidateRect(GRAPHICS_WINDOW, nullptr, FALSE);
            UpdateWindow(GRAPHICS_WINDOW);
        }
    }

    void shutdown()
    {
        if (GRAPHICS_WINDOW != nullptr) {
            DestroyWindow(GRAPHICS_WINDOW);
            GRAPHICS_WINDOW = nullptr;
        }

        if (WINDOWBUFFER.colour_buffer != nullptr) {
            VirtualFree(WINDOWBUFFER.colour_buffer, 0, MEM_RELEASE);
            WINDOWBUFFER.colour_buffer = nullptr;
        }
        if (WINDOWBUFFER.z_buffer != nullptr) {
            VirtualFree(WINDOWBUFFER.z_buffer, 0, MEM_RELEASE);
            WINDOWBUFFER.z_buffer = nullptr;
        }
        if (WINDOWBUFFER.transparency_buffer != nullptr) {
            VirtualFree(WINDOWBUFFER.transparency_buffer, 0, MEM_RELEASE);
            WINDOWBUFFER.transparency_buffer = nullptr;
        }
        CoUninitialize();
    }

}
