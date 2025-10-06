#ifndef QUADTREE
#define QUADTREE

#include <iostream>
#include <thread>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using point = glm::vec2; 
using linePos = glm::vec4;
using node_id = std::uint32_t; 
constexpr node_id null = static_cast<node_id>(-1); //compile time constant, defining what an invalid node looks like  
//static_cast<target-type>(expression), so -1 is casted to a node_id

inline point middle(const point& min, const point& max){//instead of calling function, compiler explicitly replaces where it is called with this code 
   return {(min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f}; //midpoint
};

struct box {
   point min; 
   point max; 
};

struct node {
   node_id children[2][2] = {{null, null}, {null, null}};
};

class Quadtree{
    private:
      std::vector<point> points; 
      unsigned int pC = 0; 
      
    public:
      Quadtree(std::vector<point> pts): //member initializer list 
         points(std::move(pts)) //move constructed rather than copied: steal pts from memory and move to points' location
         {}

      struct quadtree {
         box bbox; 
         node_id root; 
         std::vector<node> nodes; 
         std::vector<point> points; 
         std::vector<glm::vec2> cOM; //center of mass vec2
         std::vector<std::uint32_t> node_points_begin; 
         std::vector<glm::vec4> nodeLoc; 
         std::vector<glm::vec2> pointPositions;
         std::vector<float> cellPos; 
      };
    
      template <typename Iterator> //iterator can work with any data type 
      node_id build_impl(quadtree &tree, box const & bbox, Iterator begin, Iterator end, unsigned int depth){
         pC++; 
         if (begin == end){
         tree.pointPositions.emplace_back(glm::vec2(0.0f, 0.0f));
         return null;
         }

         node_id result = tree.nodes.size();

         tree.nodes.emplace_back(); //directly constructs at end of container 

         bool all_equal = std::all_of(begin+1, end, [&](const point &p){return p == *begin;});//const point &p is a dummy pass in so it knows not to modify begin or end
         //& specifices reference so no copy 
         //if (all_equal) return result; 

         point center = middle(bbox.min, bbox.max);

         auto mid_x = std::partition(begin, end, [center](const point & p){return p.x <= center.x;});
         auto left_begin = begin; 
         auto left_end = mid_x; 
         auto right_begin = mid_x; 
         auto right_end = end; 

      
         auto bottomLeft_end = std::partition(left_begin, left_end, [center](const point &p){return p.y <= center.y;});
    
         auto topLeft_begin = bottomLeft_end;

         auto bottomRight_end = std::partition(right_begin, right_end, [center](const point &p){return p.y <= center.y;});//lambda
         auto topRight_begin = bottomRight_end; 
      

         tree.node_points_begin.push_back(begin - tree.points.begin());

         tree.nodeLoc.emplace_back(bbox.min.x, bbox.min.y, bbox.max.x, bbox.max.y);

         box bottomLeftBox = {bbox.min, center};
         box bottomRightBox = {{center.x, bbox.min.y}, {bbox.max.x, center.y}};
         box topLeftBox = {{bbox.min.x, center.y}, {center.x, bbox.max.y}};
         box topRightBox = {center, bbox.max};

         auto count = std::distance(begin, end);
         unsigned int MAX_DEPTH = 10;

         bool can_subdivide = (count > 1) && (depth < MAX_DEPTH) && !all_equal;

         auto subdivide = can_subdivide;  // true if either normal condition or forcing

         if (subdivide) {
            tree.nodes[result].children[0][0] = build_impl(tree, bottomLeftBox, left_begin, bottomLeft_end, depth+1);
            tree.nodes[result].children[0][1] = build_impl(tree, bottomRightBox, right_begin, bottomRight_end, depth+1);
            tree.nodes[result].children[1][0] = build_impl(tree, topLeftBox, topLeft_begin, left_end, depth+1);
            tree.nodes[result].children[1][1] = build_impl(tree, topRightBox, topRight_begin, right_end, depth+1);
         } 


         int cOMCount = std::distance(begin, end); //calculate the center of masses for each node 
         if (cOMCount > 0){
            glm::vec2 com(0.0f, 0.0f);
            for (auto it = begin; it !=end; ++it){
               com+=glm::vec2(it->x, it->y);
            }
            tree.cOM.emplace_back(com/float(cOMCount));
         }

         tree.pointPositions.emplace_back(glm::vec2(begin[0].x, begin[0].y));
         tree.cellPos.emplace_back(abs(bbox.min - center));
         return result;
      }

      quadtree build(){
         quadtree result; 
         result.points = std::move(points);
         result.bbox = { { -1.f, -1.f }, { 1.f, 1.f } };
         result.root = build_impl(result, result.bbox, result.points.begin(), result.points.end(), 0);
         //.begin() pulls first element 
         result.node_points_begin.push_back(result.points.size());
         return result; 
      }
};

#endif