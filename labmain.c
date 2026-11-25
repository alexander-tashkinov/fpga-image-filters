/* main.c

   This file written 2024 by Artur Podobas and Pedro Antunes

   For copyright and licensing, see file COPYING */


/* Below functions are external and found in other files. */
extern void printc(char);
extern void print(const char*);
extern void print_dec(unsigned int);
extern void print_hex32 ( unsigned int x);

void handle_interrupt(unsigned cause) 
{}

//Written by Lukas Andersson

const char *adr = (char*) 0x2000000;
int offset = 0;

char load_char(){
  char byte = *(adr + offset);
  offset++;
  return byte;
}

void skip(int n){
  offset += n;
}

typedef struct pixel{
  unsigned char r,b,g;
}pixel;

typedef struct image{
  unsigned int rows;
  unsigned int cols;
  unsigned int maxval;

  pixel* pixels;
}image;

typedef struct kernal{
    int size;
    int sumOfValues;
    int *kernal_matrix;
}kernal;

#define ROW_MAX 1000
#define COL_MAX 1000
#define MAX_CAPACITY ((unsigned int) (ROW_MAX*COL_MAX))

static image input_image;
static image temp_image;

static pixel input_pixels[MAX_CAPACITY];
static pixel temp_pixels[MAX_CAPACITY];


void pixel_print(pixel* pix){
  int r = (int) pix->r;
  int g = (int) pix->g;
  int b = (int) pix->b;
  print("(");
  print_dec(r);
  print(",");
  print_dec(g);
  print(",");
  print_dec(b);
  print(")");

}

void image_print(image* img){
  print("\ncols: ");
  print_dec(img->cols);
  print("\nrows: ");
  print_dec(img->rows);
  print("\n");

  for (int i = 0; i < (img->cols * img->rows);i++){
    if (i%(img->cols) == 0){
      print("\n");
    }
    pixel_print(&img->pixels[i]);
  }
}

void buf_innit(unsigned int* pbuf){
    int stop = 0;    char b = '0';    int i  = 0;
    for (int i = 0; i<4;i++){pbuf[i] = 13;}   //reset "emplty value"
    while (!stop){
    b = load_char();

    if(b == (char) 0x20 || b == (char) 0x0A || i == 4){
      stop = 1;
    }else{
      pbuf[i] = b - '0';
    }
    i++;
  }
}

int buf_to_int(unsigned int buf[4]){
  int res = 0;
  for (int i = 0; i<4;i++){
    if (buf[i] == 13) {break;}
    res = res *10 + buf[i];
  }
  return res;
}

pixel load_pixel(){
  pixel pix;
  pix.r = load_char();
  pix.g = load_char();
  pix.b = load_char();
  return pix;
}

#define NO_OF_KERNALS 8

#define IDENTITY 0
#define RIDGE_DETECT 1
#define EDGE_DETECT 2
#define SHARPEN 3
#define BOX_BLUR 4
#define GAUS_BLUR3 5
#define GAUS_BLUR5 6
#define UNSHRAPEN 7

#define KERNAL_COUNT 8

//define matrixes

static int midentity[9] =      {0,0,0, 0,1,0, 0,0,0};
static int mridge_detect[9] =  {0,-1,0, -1,4,-1, 0,-1,0};
static int medge_detect[9] =   {-1,-1,-1, -1,8,-1, -1,-1,-1};
static int msharpen[9] =       {0,-1,0, -1,5,-1, 0,-1,0};
static int mbox_blur[9] =      {1,1,1, 1,1,1, 1,1,1};
static int mgaus_blur3[9]=     {1,2,1, 2,4,2, 1,2,1}; 

static int mgaus_blur5[25] =   {1,4,6,4,1, 4,16,24,16,4, 6,24,36,24,6, 4,16,24,16,4, 1,4,6,4,1};
static int munsharpen[25] =    {1,4,6,4,1, 4,16,24,16,4, 6,24,-476,24,6, 4,16,24,16,4, 1,4,6,4,1};

static kernal identity;
static kernal ridge_detect;
static kernal edge_detect;
static kernal sharpen;
static kernal box_blur;
static kernal gaus_blur3;

static kernal gaus_blur5;
static kernal unsharpen;

static kernal *kernals[NO_OF_KERNALS];

static pixel sub3[9];
static pixel sub5[25];

unsigned char ValtoBin[10] = {
  0b1000000, // 0
  0b1111001, // 1
  0b0100100, // 2
  0b0110000, // 3
  0b0011001, // 4
  0b0010010, // 5
  0b0000010, // 6
  0b1111000, // 7
  0b0000000, // 8
  0b0010000  // 9
};

void set_displays(int display_number, int value){

  if (value > 9 || display_number > 5) {return;} 

  volatile int* pDisplay = (int*) 0x04000050 + (0x4 * display_number);
  *pDisplay = ValtoBin[value];
}

void display_procent(int and, int tot){
  double pro = (double) and / (double) tot;
  pro = pro*100;

  int ipro = (int) pro;
  set_displays(0,ipro%10);
  set_displays(1,(ipro/10)%10);
  set_displays(2,ipro/100);
}

pixel *find_submatrix(image *img, int x, int y, int a) { 

  int half = a / 2; 

  // check boundaries 
  if (x - half < 0 || y - half < 0 || x + half >= img->cols || y + half >= img->rows) 
  { return 0;} // invalid request 


  pixel *sub = (a == 3 ? sub3 : sub5);

  for (int i = 0; i < a; i++) { 
    for (int j = 0; j < a; j++) { 

      int src_y = y - half + i; 
      int src_x = x - half + j; 

      sub[i * a + j] = img->pixels[src_y * img->cols + src_x]; 
    } 
  } return sub; // contiguous a*a block
}

pixel convolution(pixel *m1, kernal* ker){

  pixel sum;
  sum.r = 0;
  sum.g = 0;
  sum.b = 0;

  int kerSize = ker->size;

  for(int y=0; y<kerSize ;y++){
    for(int x=0; x<kerSize;x++){
      double ir = (double) (m1 + y * kerSize + x)->r;
      double ig = (double) (m1 + y * kerSize + x)->g;
      double ib = (double) (m1 + y * kerSize + x)->b;

      int *currentPixle = ker->kernal_matrix + y * kerSize + x;

      double j = (double) *currentPixle;

      sum.r += (ir*j)/ker->sumOfValues;
      sum.g += (ig*j)/ker->sumOfValues;
      sum.b += (ib*j)/ker->sumOfValues;
    }
  }
  return sum;
}

void apply_kernal(image* img, kernal* ker){

  int half = ker->size/2;

  temp_image.cols   = img->cols - (half*2);
  temp_image.rows   = img->rows - (half*2);
  temp_image.maxval = img->maxval;
  temp_image.pixels = temp_pixels;


    //res[y][x] = res[y * res->cols + x]
    for (int y = half; y < img->rows - half; y++) {
      display_procent(y,img->rows);
      for (int x = half; x < img->cols - half; x++) { 

        pixel* sub = find_submatrix(img,x,y,ker->size);

        pixel con = convolution(sub,ker);
        temp_image.pixels[(y-half) * temp_image.cols + (x-half)] = con;
    } 
  } 
  img->pixels = temp_image.pixels;
  img->cols = temp_image.cols;
  img->rows = temp_image.rows;
}

int noOfDigits(int a){
  if (0<a  && a<10)   {return 1;}
  if (9<a  && a<100)  {return 2;}
  if (99<a && a<1000) {return 3;}
  if (999<a)          {return 4;}
  else{return -1;}
}

int get_switches(void){
  volatile int* pSwitches = (int*) 0x04000010;
  return *pSwitches;
}

int get_switch(int n){
  return (get_switches() >> n) & 1; // returnerar n'te switchen
}

int get_btn(void){
  volatile int* pButton = (int*) 0x040000d0;
  int btn = *pButton & 0x1;   // oftast: 1=släppt, 0=tryckt (aktiv-låg)
  return btn;
}

//---------------Written by Lukas Andersson stop---------------//


//---------------Written by Alexander Tashkinov start---------------//

static int write_offset;
typedef unsigned char u8;

static volatile u8 *const image_mem = (volatile u8 *) 0x2000000u;

void reset_write(void){
    write_offset = 0;
}

void write_char(char c){
    image_mem[write_offset] = (u8)c;
    write_offset++;
}

static void write_unsigned(unsigned int value){
    char buf[10];
    int i = 0;

    if (value == 0){
        write_char('0');
        return;
    }

    while (value > 0 && i < (int)sizeof(buf)){
        buf[i++] = (char)('0' + (value % 10));
        value /= 10;
    }

    while (i--){
        write_char(buf[i]);
    }
}

void write_int(int value){
    if (value < 0){
        write_char('-');
        write_unsigned((unsigned int)(-value));
    } else {
        write_unsigned((unsigned int)value);
    }
}

int write_image(image *img){

  offset = 0;

    if (!img || !img->pixels){
        return -1;
    }

    unsigned int cols = img->cols;
    unsigned int rows = img->rows;
    unsigned int maxval = img->maxval;
    if (cols == 0 || rows == 0 || maxval == 0){
        return -2;
    }

    unsigned int pixel_count = cols * rows;
    if (pixel_count > MAX_CAPACITY){
        return -3;
    }
    if (maxval > 255u){
        return -4;
    }

    reset_write();

    write_char('P');
    write_char('6');
    write_char('\n');
    write_int((int)cols);
    write_char(' ');
    write_int((int)rows);
    write_char('\n');
    write_int((int)maxval);
    write_char('\n');

    for (unsigned int i = 0; i < pixel_count; ++i){
        display_procent(i,pixel_count);
        pixel p = img->pixels[i];
        write_char((char)p.r);
        write_char((char)p.g);
        write_char((char)p.b);
    }

    return 0;
}

/* Enkel edge-detektering för KEY0 (fallande flank 1→0) */
static int prev_btn;

void ui_init(void){
  prev_btn = get_btn();   // spara startläge
}

/* returnerar 1 exakt när KEY0 trycks ned (aktiv-låg) */
int key1_pressed_edge(void){
  int now = get_btn();
  int pressed = (prev_btn == 1) && (now == 0);
  prev_btn = now;
  if (pressed){
    // enkel debounce
    for (volatile int i=0; i<30000; ++i) { }
  }
  return pressed;
}

typedef unsigned char uint8_t;

unsigned char aHELLO[6] = {
    0x09, // H
    0x06, // E
    0x47, // L
    0x47, // L
    0x40, // O
    0x7F  // blank
};

void display_array(unsigned char* array){
  for (int i = 0; i <= 5; i++){
    volatile int* pDisplay = (volatile int*)(0x04000050u + 0x10u * (unsigned)(5 - i)); // HEX5..HEX0
    *pDisplay = array[i];
  }
}

void clear_display(){
  for (int i = 0; i <= 5; i++){
    volatile int* pDisplay = (volatile int*)(0x04000050u + 0x10u * (unsigned)i);
    *pDisplay = 0x7F;
  }
}

//---------------Written by Alexander Tashkinov stop---------------//



int main(void) {
  print("Initializing kernals...");

  identity.size     = 3; identity.sumOfValues     = 1;    identity.kernal_matrix      = midentity;    kernals[IDENTITY]     = &identity;
  ridge_detect.size = 3; ridge_detect.sumOfValues = 1;    ridge_detect.kernal_matrix = mridge_detect; kernals[RIDGE_DETECT] = &ridge_detect;
  edge_detect.size  =3; edge_detect.sumOfValues   = 1;    edge_detect.kernal_matrix  = medge_detect;  kernals[EDGE_DETECT]  = &edge_detect;
  sharpen.size      =3; sharpen.sumOfValues       = 1;    sharpen.kernal_matrix      = msharpen;      kernals[SHARPEN]      = &sharpen;
  box_blur.size     =3; box_blur.sumOfValues      = 9;    box_blur.kernal_matrix     = mbox_blur;     kernals[BOX_BLUR]     = &box_blur;
  gaus_blur3.size   =3; gaus_blur3.sumOfValues    = 16;   gaus_blur3.kernal_matrix   = mgaus_blur3;   kernals[GAUS_BLUR3]   = &gaus_blur3;
  gaus_blur5.size   =5; gaus_blur5.sumOfValues    = 256;  gaus_blur5.kernal_matrix   = mgaus_blur5;   kernals[GAUS_BLUR5]   = &gaus_blur5;
  unsharpen.size    =5; unsharpen.sumOfValues     = -256; unsharpen.kernal_matrix    = munsharpen;    kernals[UNSHRAPEN]    = &unsharpen;

  print("Kernals initialized\n");

  skip(3); //  skip "P6 "
  
  unsigned int buff[4] = {13,13,13,13};
  buf_innit(buff);
  int cols = buf_to_int(buff);
  
  buf_innit(buff);
  int rows = buf_to_int(buff);

  skip(4); // skip maxval

  
  input_image.cols = cols;
  input_image.rows = rows;
  input_image.maxval = 255;
  input_image.pixels = input_pixels;

  
  for (int i = 0; i < (rows*cols); i++){
    display_procent(i,(rows*cols));
    input_image.pixels[i] = load_pixel();
  }
  
  int go = 0;
  display_array(aHELLO);
  while (!go){
    if (key1_pressed_edge()){go = 1;}
  }

  clear_display();

  int sw = get_switches();
  int f1 = sw & 0b111;
  int chain = get_switch(5);
  int f2 = (sw>>7) & 0b111;

  apply_kernal(&input_image,kernals[f1]);
  if (chain){
  apply_kernal(&input_image,kernals[f2]);
  }

  write_offset = 0;

  write_image(&input_image);

  int header_size = 9 + noOfDigits(input_image.cols)+ noOfDigits(input_image.rows);

  int size = header_size + (input_image.cols*input_image.rows*3);
  print("\nNew size:" );
  print_dec(size);
  print("\n");
  return 0;
}

//jtagd --user-start && dtekv-upload ./<insert_name>.ppm 0x2000000 && make && dtekv-run main.bin
//dtekv-download ./name.ppm 0x2000000 <insert_size>



